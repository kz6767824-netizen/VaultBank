#include "bank.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace vb;
namespace fs = std::filesystem;
namespace {
struct TempDir {
    fs::path path = fs::temp_directory_path() /
                    ("VaultBank-test-" +
                     std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    TempDir() { require(fs::create_directory(path), "Cannot create isolated test area."); }
    ~TempDir() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

template <class Test> void rejected(Test test) {
    try {
        test();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected rejection.");
}

void testStorage() {
    TempDir tmp;
    const auto root = tmp.path;
    const S time = "2025-01-31T12:34:56Z";
    const S a = "ACC-000001", b = "ACC-000002";
    const Args interest = {"INTEREST", a, "2025-01"};
    {
        FileRepository repo(root.string());
        rejected([&] { FileRepository competing(root.string()); });
        auto bank = repo.load();
        require(bank.events().empty(), "Nonempty new data.");
        for (const auto &command :
             std::vector<Args>{{"REGISTER", "Lina North", "", "", "Sample City"},
                               {"OPEN", "CUS-000001", "SAVINGS", "10000"},
                               {"OPEN", "CUS-000001", "CHECKING", "5000"},
                               interest,
                               {"TRANSFER", a, b, "50"},
                               {"REVERSE", "TXN-00000004", "Test \"quote\" | slash \\"}}) {
            auto next = bank.preview(command, time);
            repo.save(next);
            bank = std::move(next);
        }
        repo.backup();
        repo.save(bank.preview({"DEPOSIT", a, "10"}, time));
    }
    {
        FileRepository repo(root.string());
        auto bank = repo.load();
        bank.verify();
        require(bank.account(a).balance().p == 1006000 && bank.account(b).balance().p == 500000,
                "Balances changed after restart.");
        rejected([&] { bank.preview(interest, time); });
        rejected([&] { bank.preview({"REVERSE", "TXN-00000004", "again"}, time); });
        const auto stage = root / "session.lock" / "vault.tmp";
        fs::create_directory(stage);
        rejected([&] {
            auto candidate = bank.preview({"TRANSFER", a, b, "500"}, time);
            repo.save(candidate);
            bank = std::move(candidate);
        });
        fs::remove(stage);
        require(bank.ledger().size() == 6 && bank.account(a).balance().p == 1006000 &&
                    bank.account(b).balance().p == 500000,
                "Failed transfer changed live state.");
        auto disk = repo.load();
        require(disk.ledger().size() == 6 && disk.account(a).balance().p == 1006000 &&
                    disk.account(b).balance().p == 500000,
                "Failed transfer changed disk.");
        repo.failure("simulated\nfailure");
        require(fs::file_size(root / "failures.txt") > 0, "Missing diagnostics.");
        require(repo.restore(true).ledger().size() == 5, "Previous not restored.");
        require(repo.restore(true).ledger().size() == 6, "Previous did not rotate.");
        std::ofstream(root / "vault.txt") << "broken\n";
        rejected([&] { repo.load(); });
        rejected([&] { repo.save(BankService{}); });
        rejected([&] { repo.backup(); });
        bank = repo.restore(false);
        require(fs::exists(root / "damaged-1.txt") && bank.ledger().size() == 5,
                "Manual recovery failed.");
        require(repo.load().ledger().back().reason == "Test \"quote\" | slash \\", "Escaping.");
        std::ofstream(root / "backup.txt") << "bad";
        rejected([&] { repo.restore(false); });
        require(repo.load().ledger().size() == 5, "Bad restore modified valid snapshot.");
        // Valid damage checksum, but deliberately inconsistent materialized record.
        const auto path = root / "vault.txt";
        std::ifstream in(path, std::ios::binary);
        S text{std::istreambuf_iterator<char>(in), {}};
        in.close();
        text.resize(text.rfind("CHECK "));
        text.at(text.find("ACCOUNT ") + 8) = 'X';
        std::uint64_t sum = 14695981039346656037ULL;
        for (char c : text)
            sum = (sum ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
        std::ofstream(path, std::ios::binary) << text << "CHECK " << sum << '\n';
        rejected([&] { repo.load(); });
    }
    require(!fs::exists(root / "session.lock"), "Session lock leaked.");
}
} // namespace
int main() {
    try {
        testStorage();
        std::cout << "Storage checks passed.\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
