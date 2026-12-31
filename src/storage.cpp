#include "bank.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>

namespace vb {
namespace fs = std::filesystem;
namespace {
constexpr auto schema = "VAULTBANK 1 PKR-PAISA";
constexpr auto lockName = "session.lock";

S readText(const fs::path &path) {
    require(fs::is_regular_file(path), "Expected a regular VaultBank file.");
    std::ifstream input(path, std::ios::binary);
    require(input.is_open(), "Cannot open snapshot.");
    S data{std::istreambuf_iterator<char>(input), {}};
    require(!input.bad() && fs::file_size(path) == data.size(), "Incomplete snapshot read.");
    return data;
}

void stage(const fs::path &path, const S &data) {
    require(!fs::is_symlink(path), "Unsafe staging path.");
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output.write(data.data(), static_cast<std::streamsize>(data.size()));
    output.close();
    require(output.good() && readText(path) == data, "Could not stage snapshot.");
}

// Accidental-damage check only. Full semantic validation follows via event replay.
S footer(const S &data) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (char c : data) {
        hash ^= static_cast<unsigned char>(c);
        hash *= 1099511628211ULL;
    }
    return "CHECK " + std::to_string(hash) + "\n";
}

void preserve(const fs::path &root, const S &data, const fs::path &destination) {
    const auto temp = root / lockName / "copy.tmp";
    stage(temp, data);
    fs::rename(temp, destination);
}
} // namespace

FileRepository::FileRepository(S directory) : dir(fs::absolute(directory).string()) {
    fs::create_directories(dir);
    require(fs::create_directory(fs::path(dir) / lockName),
            "Data directory locked. See docs/STORAGE.md before clearing a stale lock.");
}

FileRepository::~FileRepository() {
    std::error_code ignored;
    const auto lock = fs::path(dir) / lockName;
    fs::remove(lock / "vault.tmp", ignored);
    fs::remove(lock / "copy.tmp", ignored);
    fs::remove(lock, ignored);
}

S FileRepository::serialize(const BankService &bank) {
    std::ostringstream out;
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out << schema << '\n';
    for (const auto &e : bank.events()) {
        out << "EVENT " << e.time;
        for (const auto &arg : e.args)
            out << ' ' << std::quoted(arg);
        out << '\n';
    }
    out << "COUNTS " << bank.cs.size() << ' ' << bank.ac.size() << ' ' << bank.tx.size() << '\n';
    for (const auto &[id, c] : bank.cs)
        out << "CUSTOMER " << id << ' ' << c.time << ' ' << c.active << ' ' << std::quoted(c.name) << ' '
            << std::quoted(c.email) << ' ' << std::quoted(c.phone) << ' ' << std::quoted(c.city) << '\n';
    for (const auto &[id, a] : bank.ac)
        out << "ACCOUNT " << id << ' ' << a->owner << ' ' << a->type() << ' ' << a->opened << ' '
            << a->status() << ' ' << a->overdraft() << ' ' << a->balance().p << ' '
            << std::quoted(a->closed()) << '\n';
    for (const auto &[id, month] : bank.periods)
        out << "INTEREST " << id << ' ' << month << '\n';
    for (const auto &t : bank.tx) {
        out << "TX " << t.id << ' ' << t.time << ' ' << t.type << ' ' << t.from << ' '
            << std::quoted(t.to) << ' ' << t.amount.p << ' ' << t.fee.p << ' ' << t.before.p << ' '
            << t.after.p << ' ' << t.toBefore.p << ' ' << t.toAfter.p << ' ' << std::quoted(t.month)
            << ' ' << std::quoted(t.ref) << ' ' << std::quoted(t.reason) << '\n';
        for (const auto &line : t.lines)
            out << "POST " << line.account << ' ' << line.debit.p << ' ' << line.credit.p << '\n';
    }
    auto data = out.str();
    return data + footer(data);
}

BankService FileRepository::decode(const S &data) {
    const auto pos = data.rfind("\nCHECK ");
    require(pos != S::npos && data.substr(pos + 1) == footer(data.substr(0, pos + 1)),
            "Snapshot checksum failed.");
    std::istringstream input(data);
    S line;
    require(std::getline(input, line) && line == schema, "Unsupported snapshot format.");
    BankService bank;
    while (std::getline(input, line) && line.starts_with("EVENT ")) {
        std::istringstream fields(line.substr(6));
        S time, arg;
        fields >> time;
        Args args;
        while (fields >> std::quoted(arg))
            args.push_back(arg);
        require(!args.empty(), "Empty event.");
        bank.apply(args, time);
    }
    bank.verify();
    require(serialize(bank) == data, "Stored records disagree with event history.");
    return bank;
}

BankService FileRepository::load() const {
    const fs::path root(dir);
    if (fs::exists(root / "vault.txt"))
        return decode(readText(root / "vault.txt"));
    require(!fs::exists(root / "previous.txt") && !fs::exists(root / "backup.txt"),
            "Missing current snapshot. Restore a valid copy.");
    return {};
}

void FileRepository::install(const S &data, bool recovery) const {
    const fs::path root(dir);
    const auto temp = root / lockName / "vault.tmp";
    const auto current = root / "vault.txt";
    stage(temp, data);
    decode(readText(temp));
    if (fs::exists(current)) {
        const S old = readText(current);
        bool valid = true;
        try {
            decode(old);
        } catch (const std::exception &) {
            if (!recovery)
                throw;
            valid = false;
        }
        if (valid)
            preserve(root, old, root / "previous.txt");
        else {
            unsigned n = 0;
            fs::path quarantine;
            do {
                quarantine = root / ("damaged-" + std::to_string(++n) + ".txt");
            } while (fs::exists(quarantine));
            preserve(root, old, quarantine);
        }
    }
    fs::rename(temp, current);
}

void FileRepository::save(const BankService &bank) const {
    bank.verify();
    install(serialize(bank), false);
}

void FileRepository::backup() const {
    const fs::path root(dir);
    const S data = readText(root / "vault.txt");
    decode(data);
    preserve(root, data, root / "backup.txt");
}

BankService FileRepository::restore(bool previous) const {
    const auto data = readText(fs::path(dir) / (previous ? "previous.txt" : "backup.txt"));
    auto bank = decode(data);
    install(data, true);
    return bank;
}

void FileRepository::failure(S message) const {
    try {
        std::replace_if(
            message.begin(), message.end(), [](unsigned char c) { return c < 32 || c == 127; }, ' ');
        std::fstream out(fs::path(dir) / "failures.txt", std::ios::out | std::ios::app);
        out << now() << ' ' << std::quoted(message) << '\n';
    } catch (...) { /* A diagnostic must never change a financial result. */
    }
}
} // namespace vb
