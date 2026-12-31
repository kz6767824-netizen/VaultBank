#include "reports.hpp"
#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <iostream>
#ifdef _WIN32
#define NOMINMAX
#include <io.h>
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace vb {
namespace {
struct Cancel {};
struct End {};
size_t width() {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
        return static_cast<size_t>(info.srWindow.Right - info.srWindow.Left + 1);
    char buffer[8]{};
    auto length = GetEnvironmentVariableA("COLUMNS", buffer, sizeof buffer);
    const char *columns = length && length < sizeof buffer ? buffer : nullptr;
#else
    winsize info{};
    if (ioctl(1, TIOCGWINSZ, &info) == 0 && info.ws_col)
        return info.ws_col;
    auto columns = std::getenv("COLUMNS");
#endif
    if (columns) {
        const auto end = columns + std::char_traits<char>::length(columns);
        size_t n{};
        auto parsed = std::from_chars(columns, end, n);
        if (parsed.ec == std::errc{} && parsed.ptr == end && n >= 60 && n <= 500)
            return n;
    }
    return 100;
}
bool interactive() {
#ifdef _WIN32
    return _isatty(0) && _isatty(1);
#else
    return isatty(0) && isatty(1);
#endif
}
S ask(S prompt) {
    std::cout << prompt << " > " << std::flush;
    S value;
    bool bad = false;
    for (;;) {
        char c;
        if (!std::cin.get(c)) {
            if (value.empty() || std::cin.bad() || !std::cin.eof())
                throw End{};
            break;
        }
        if (c == '\n')
            break;
        if (c == '\r' && std::cin.peek() == '\n')
            continue;
        if (value.size() >= 160 || static_cast<unsigned char>(c) < 32 || c == 127)
            bad = true;
        else
            value += c;
    }
    if (!interactive())
        std::cout << '\n';
    require(!bad, "Use up to 160 bytes of printable text.");
    if (value == "/back" || value == "/cancel")
        throw Cancel{};
    return value;
}
void confirm(S action) {
    if (ask(action + " [yes/no]") != "yes")
        throw Cancel{};
}
struct Console {
    BankService &bank;
    FileRepository *repo;
    S directory;
    bool color;
    ReportGenerator reports;

    void message(S text, S code = "36") const {
        if (color)
            std::cout << "\033[" << code << "m";
        const auto limit = width();
        if (text.find('\n') == S::npos) {
            while (text.size() > limit) {
                auto end = text.rfind(' ', limit);
                if (end == S::npos || !end) {
                    end = limit;
                    while (end && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80)
                        --end;
                    if (!end)
                        end = limit;
                }
                std::cout << text.substr(0, end) << '\n';
                text.erase(0, end + (text[end] == ' ' ? 1u : 0u));
            }
        }
        std::cout << text;
        if (color)
            std::cout << "\033[0m";
        std::cout << "\n";
    }
    void display(const Report &report, bool paginate = true) const {
        size_t n = 0;
        bool page = paginate && interactive();
        for (auto &line : render(report, width())) {
            if (page && n && n % 20 == 0)
                ask("Enter for more, /back to stop");
            if (line.starts_with("-- "))
                message(line, "94");
            else
                std::cout << line << '\n';
            ++n;
        }
    }
    void offerExport(const Report &report) const {
        S format = ask("Export txt / csv / html or Enter to return");
        if (!format.empty())
            message("Saved " + exportReport(report, directory, format), "32");
    }
    void show(const Report &report, bool offer = true) const {
        display(report, offer);
        if (offer)
            offerExport(report);
    }
    void customerDirectory(const Report &full) const {
        Table list{"Customer directory", {"Customer ID", "Name", "City", "Accounts", "Status"}, {}};
        const auto &columns = full.front().columns;
        const auto count = static_cast<size_t>(std::find(columns.begin(), columns.end(), "Accounts") -
                                               columns.begin());
        for (const auto &row : full.front().rows) {
            const auto &c = bank.customers().at(row.front());
            list.add({c.id, c.name, c.city, row.at(count), c.active ? "ACTIVE" : "INACTIVE"});
        }
        display({std::move(list)});
        offerExport(full);
    }
    void accountDirectory(const Report &full, bool detail) const {
        Table list{"Account directory",
                   {"Account ID", "Type", "Customer", "Balance", "Cash available", "Status"}, {}};
        for (const auto &row : full.front().rows) {
            const auto &a = bank.account(row.front());
            if (detail) {
                Table profile{"Account profile / " + a.id, {"Field", "Value"},
                              {{"Owner", bank.customers().at(a.owner).name},
                               {"Customer", a.owner},
                               {"Product", a.type()},
                               {"Status", a.status()},
                               {"Opened UTC", a.opened},
                               {"Balance", a.balance().str()},
                               {"Minimum permitted", a.floor().str()},
                               {"Overdraft option", a.overdraft() ? "Enabled" : "Disabled"},
                               {"Available overdraft", a.availableOverdraft().str()},
                               {"Cash withdrawal fee", a.calculateFee().str()},
                               {"Cash available after fee", a.availableWithdrawal().str()},
                               {"Annual interest", std::to_string(a.annualBasisPoints()) + " basis points"}}};
                if (!a.closed().empty())
                    profile.add({"Closed UTC", a.closed()});
                if (a.annualBasisPoints())
                    profile.add({"Interest policy", "Active month-end snapshot"});
                display({std::move(profile)});
                offerExport(full);
                return;
            }
            list.add({a.id, a.type(), a.owner, a.balance().str(), a.availableWithdrawal().str(), a.status()});
        }
        display({std::move(list)});
        offerExport(full);
    }
    void commit(Args args) {
        auto candidate = bank.preview(args, now());
        auto start = bank.ledger().size();
        const auto &entries = candidate.ledger();
        message("Preview / " + args.front(), "33");
        if (args[0] == "REGISTER" || args[0] == "EDIT") {
            const auto &c = args[0] == "REGISTER" ? candidate.customers().rbegin()->second
                                                  : candidate.customers().at(args[1]);
            display({{"Customer / " + c.id, {"Field", "Value"},
                      {{"Name", c.name}, {"Email", c.email}, {"Phone", c.phone}, {"City", c.city}}}}, false);
        } else {
            message("Reference  " + args[1]);
        }
        if (args[0] == "CLOSE" && entries.size() == start)
            message("Zero balance. Closure requires no settlement.");
        if (args[0] == "INTEREST")
            message(args[2] + " | eligible credits: " + std::to_string(entries.size() - start));
        Money total{};
        for (size_t i = start; i < entries.size(); ++i) {
            const auto &t = entries[i];
            total = total + t.amount;
            Table preview{t.type + " / " + t.id, {"Field", "Value"},
                          {{"Amount", t.amount.str()}, {"Fee", t.fee.str()}}};
            if (t.type == "WITHDRAW")
                preview.add({"Total deduction", (t.amount + t.fee).str()});
            if (t.type == "REVERSE")
                preview.add({"Reason", t.reason});
            auto change = [&](S role, const S &id, Money before, Money after) {
                const auto &a = candidate.account(id);
                preview.add({role, id + " / " + a.type()});
                preview.add({"Customer", a.owner});
                preview.add({"Name", candidate.customers().at(a.owner).name});
                preview.add({"Before", before.str()});
                preview.add({"Expected balance", after.str()});
                if (t.type == "WITHDRAW")
                    preview.add({"Cash available after fee", a.availableWithdrawal().str()});
            };
            change(t.to.empty() ? "Account" : "Source", t.from, t.before, t.after);
            if (!t.to.empty())
                change("Destination", t.to, t.toBefore, t.toAfter);
            display({std::move(preview)}, false);
        }
        if (entries.size() - start > 1)
            message("Total credits " + total.str());
        confirm("Commit this change?");
        if (repo) {
            try {
                repo->save(candidate);
            } catch (const std::exception &e) {
                throw std::runtime_error(S("Storage operation failed. ") + e.what());
            }
        }
        bank = std::move(candidate);
        message("Committed", "32");
        for (size_t i = start; i < bank.ledger().size(); ++i)
            show(reports.receipt(bank.ledger()[i]), false);
    }
    void customers() {
        message("Customers", "94");
        S option = ask("1 Register    2 List/search    3 Edit\n4 Deactivate  5 Reactivate");
        if (option == "2") {
            S query = ask("ID or partial name (blank for all)");
            auto full = reports.customers(query, ask("ACTIVE / INACTIVE / blank"));
            if (bank.customers().contains(query))
                show(full);
            else
                customerDirectory(full);
        } else if (option == "1" || option == "3") {
            Args args{option == "1" ? "REGISTER" : "EDIT"};
            if (option == "3")
                args.push_back(ask("Customer ID"));
            for (auto prompt : {"Full name", "Email (optional)", "Phone (optional)", "City"})
                args.push_back(ask(prompt));
            commit(args);
        } else {
            require(option == "4" || option == "5", "Unknown customer action");
            commit({option == "4" ? "DEACTIVATE" : "ACTIVATE", ask("Customer ID")});
        }
    }
    void accounts() {
        message("Accounts", "94");
        S option = ask("1 Open     2 List/search   3 Freeze    4 Unfreeze\n"
                       "5 Settle and close\n6 Enable overdraft         7 Disable overdraft");
        if (option == "1")
            commit({"OPEN", ask("Customer ID"), ask("SAVINGS / CHECKING"), ask("Opening PKR")});
        else if (option == "2") {
            S id = ask("Account ID or blank");
            S type = ask("SAVINGS / CHECKING / blank");
            accountDirectory(reports.accounts(id, type, ask("ACTIVE / FROZEN / CLOSED / blank")),
                             !id.empty());
        } else {
            const std::map<S, S> actions = {
                {"3", "FREEZE"}, {"4", "UNFREEZE"}, {"5", "CLOSE"}, {"6", "ENABLE"}, {"7", "DISABLE"}};
            require(actions.contains(option), "Unknown account action");
            commit({actions.at(option), ask("Account ID")});
        }
    }
    void history(bool statement) {
        Filter f;
        f.account = ask(statement ? "Account ID" : "Account ID or blank");
        require(!statement || !f.account.empty(), "Account ID required");
        f.first = ask("From YYYY-MM-DD or blank");
        f.last = ask("Through YYYY-MM-DD or blank");
        if (!statement) {
            f.transaction = ask("Transaction ID or blank");
            f.type = ask("OPEN / DEPOSIT / WITHDRAW / TRANSFER\nINTEREST / REVERSE / CLOSE or blank");
            S low = ask("Minimum PKR or blank");
            S high = ask("Maximum PKR or blank");
            if (!low.empty())
                f.low = Money::parse(low);
            if (!high.empty())
                f.high = Money::parse(high);
            S order = ask("Sort by amount or Enter for chronological");
            require(order.empty() || order == "amount", "Type amount or leave empty");
            f.byAmount = !order.empty();
        }
        show(reports.history(f, statement));
    }
    void reportMenu() {
        message("Reports", "94");
        S option = ask("1 Statement       2 Customer      3 Receipt\n4 Monthly totals  5 Portfolio");
        if (option == "1")
            history(true);
        else if (option == "2")
            show(reports.customers(ask("Customer ID or blank"), ""));
        else if (option == "3") {
            S id = ask("Transaction ID");
            for (auto &t : bank.ledger())
                if (t.id == id) {
                    show(reports.receipt(t));
                    return;
                }
            throw std::runtime_error("Unknown transaction");
        } else if (option == "4") {
            S month = ask("UTC posting month YYYY-MM");
            require(validDate(month + "-01"), "Invalid month");
            show(reports.portfolio(false, month));
        } else if (option == "5")
            show(reports.portfolio());
        else
            throw std::runtime_error("Unknown report");
    }
    void recovery() {
        if (!repo) {
            confirm("Reset fictional demo?");
            bank = BankService::demo();
            message("Demo reset", "32");
            return;
        }
        S option = ask("1 Backup  2 Restore backup  3 Restore previous snapshot");
        if (option == "1") {
            confirm("Replace manual backup?");
            repo->backup();
            message("Backup saved", "32");
        } else {
            require(option == "2" || option == "3", "Unknown recovery option");
            confirm("Replace current records and discard newer changes?");
            bank = repo->restore(option == "3");
            message("Restored", "32");
        }
    }
    void dispatch(S option) {
        if (option == "1") {
            message("Dashboard  /  All accounts and transactions", "94");
            show(reports.portfolio(true), false);
            if (bank.customers().empty())
                message("Start with 2 Customers, then use 3 Accounts.");
        } else if (option == "2")
            customers();
        else if (option == "3")
            accounts();
        else if (option == "4" || option == "5")
            commit({option == "4" ? "DEPOSIT" : "WITHDRAW", ask("Account ID"), ask("Amount PKR")});
        else if (option == "6")
            commit({"TRANSFER", ask("Source ID"), ask("Destination ID"), ask("Amount PKR")});
        else if (option == "7")
            history(false);
        else if (option == "8")
            commit({"INTEREST", ask("Savings ID or * for batch"), ask("Snapshot YYYY-MM")});
        else if (option == "9")
            reportMenu();
        else if (option == "10")
            show(reports.portfolio());
        else if (option == "11")
            show(reports.reconciliation());
        else if (option == "12")
            recovery();
        else if (option == "13")
            message("Use fictional details only. Register a customer first.\n"
                    "Enter PKR as 1250.50. Use uppercase IDs and types.\n"
                    "Interest treats today's balance as the month-end snapshot.\n"
                    "Only transfers may be reversed. Type yes to confirm.\n"
                    "Use /back or /cancel to return to the main menu.");
        else if (option == "14")
            commit({"REVERSE", ask("Original transfer ID"), ask("Reason")});
        else
            throw std::runtime_error("Choose a listed number");
    }
};
} // namespace
int run(BankService &bank, FileRepository *repo, S exportDir, bool color) {
    color = color && interactive();
#ifdef _WIN32
    DWORD mode{};
    const auto output = GetStdHandle(STD_OUTPUT_HANDLE);
    SetLastError(ERROR_SUCCESS);
    GetEnvironmentVariableA("NO_COLOR", nullptr, 0);
    color = color && GetLastError() == ERROR_ENVVAR_NOT_FOUND && GetConsoleMode(output, &mode) &&
            (mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
#else
    auto term = std::getenv("TERM");
    color = color && !std::getenv("NO_COLOR") && term && S(term) != "dumb";
#endif
    Console ui{bank, repo, exportDir, color, ReportGenerator(bank)};
    ui.message(S(std::min<size_t>(width(), 72), '='));
    ui.message("VAULTBANK  |  Virtual Banking Management System", "1;36");
    ui.message("Educational simulation  /  Fictional data only", "94");
    ui.message("Use /back or /cancel to leave a form.");
    for (;;) {
        ui.message("\n" + S(std::min<size_t>(width(), 72), '-'));
        ui.message(repo ? "VAULTBANK  /  Main menu  /  Local simulation"
                        : "VAULTBANK  /  DEMO  /  In-memory simulation", "1;36");
        std::cout << " 1 Dashboard       2 Customers       3 Accounts\n"
                     " 4 Deposit         5 Withdraw        6 Transfer\n"
                     " 7 History         8 Interest        9 Reports\n"
                     "10 Analytics      11 Verify         12 "
                  << (repo ? "Backup / restore" : "Reset demo")
                  << "\n13 Help           14 Reverse         0 Exit\n";
        try {
            S option = ask("Select");
            if (option == "0")
                return 0;
            ui.dispatch(option);
        } catch (const End &) {
            if (std::cin.bad() || !std::cin.eof()) {
                ui.message("Input failure", "31");
                return 1;
            }
            return 0;
        } catch (const Cancel &) {
            ui.message("Cancelled", "33");
        } catch (const std::exception &e) {
            ui.message(S("Error: ") + e.what(), "31");
            if (repo)
                repo->failure(e.what());
        }
    }
}
} // namespace vb
