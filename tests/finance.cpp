#include "bank.hpp"
#include <iostream>
#include <limits>
#include <random>
#include <type_traits>

namespace {
using namespace vb;
using I = std::int64_t;
const S a = "ACC-000001", b = "ACC-000002", customer = "CUS-000001";
const S timepoint = "2026-02-28T23:59:59Z";

template <class F> void rejects(F action, S label) {
    try {
        action();
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("Unexpected acceptance of " + label);
}

void moneyTests() {
    using M = Money;
    require((M::parse("0.10") + M::parse("0.20")).p == 30, "case 1 precision");
    require(M::parse("1.5").p == 150 && M::parse("1").p == 100 && M::parse("0.01").p == 1 &&
                M::parse("0").p == 0,
            "decimal places");
    require(M::parse("12500.75").str() == "PKR 12,500.75", "separators");
    require(M::parse("90000000000000.00").p == 9000000000000000LL, "limit");
    for (S input :
         {"", " 1", "1 ", "1.2.3", "-1", "+1", "1.", ".01", "1.234", "1.a", "1e1", "NaN", "inf", "12abc",
          "1,000", "90000000000000.01", "99999999999999999999999999999999999999999999"})
        rejects([&] { M::parse(input); }, "money " + input);

    constexpr M lo{std::numeric_limits<I>::min()}, hi{std::numeric_limits<I>::max()};
    require(lo.str() == "-PKR 92,233,720,368,547,758.08", "signed minimum");
    require((lo - lo).p == 0 && (lo + hi).p == -1, "boundary arithmetic");
    rejects([&] { return hi + M{1}; }, "positive overflow");
    rejects([&] { return lo + M{-1}; }, "negative overflow");
    rejects([&] { return M{} - lo; }, "minimum subtraction");
    rejects([&] { return lo - M{1}; }, "subtraction underflow");
    rejects([&] { return hi.scale(2, 1); }, "scaling overflow");
    rejects([&] { return lo.scale(1, 0); }, "zero denominator");
    require(lo.scale(2, 2) == lo && hi.scale(600, 120000).p == 46116860184273879LL,
            "intermediate product would overflow int64");
    for (I p = 0; p <= 200000; ++p)
        require(M{p}.scale(600, 120000).p == (p + 100) / 200, "half-up reference");
    require(validDate("2000-02-29") && !validDate("1900-02-29") && !validDate("2026-04-31") &&
                !validDate("2026-1-01"),
            "dates");
}

void checkJournal(const BankService &bank) {
    bank.verify();
    std::map<S, I> net;
    std::set<S> ids;
    for (const auto &t : bank.ledger()) {
        require(ids.insert(t.id).second && t.lines.size() >= 2, "journal structure");
        I debit = 0, credit = 0;
        for (const auto &line : t.lines) {
            require((line.debit.p > 0 && !line.credit.p) || (line.credit.p > 0 && !line.debit.p),
                    "one side per line");
            debit += line.debit.p;
            credit += line.credit.p;
            if (bank.accounts().contains(line.account))
                net[line.account] += line.credit.p - line.debit.p;
        }
        require(debit == credit && debit == t.amount.p + t.fee.p, "journal sums");
    }
    for (const auto &[id, account] : bank.accounts())
        require(account->balance().p == net[id], "replayed balance " + id);
}

struct Scenario {
    BankService bank;
    void perform(Args args) {
        bank = bank.preview(args, timepoint);
        checkJournal(bank);
    }
    void deny(Args args) {
        const auto count = bank.events().size(), transactions = bank.ledger().size();
        std::map<S, Money> before;
        for (const auto &[id, acct] : bank.accounts())
            before[id] = acct->balance();
        rejects([&] { bank.preview(args, timepoint); }, args.at(0));
        require(bank.events().size() == count && bank.ledger().size() == transactions,
                "failed command committed");
        for (const auto &[id, balance] : before)
            require(bank.account(id).balance() == balance, "failed command changed balance");
        checkJournal(bank);
    }
    void expect(S id, I paisas) const {
        require(bank.account(id).balance().p == paisas, "expected " + id + " " + Money{paisas}.str());
    }
    Scenario(S type, S amount) {
        perform({"REGISTER", "Fictional Tester", "", "", "Test City"});
        perform({"OPEN", customer, type, amount});
    }
};

void lifecycle() {
    static_assert(std::is_abstract_v<Account> && std::has_virtual_destructor_v<Account>);
    Scenario s("SAVINGS", "2000");
    s.perform({"EDIT", customer, "Updated Tester", "", "", "New City"});
    require(s.bank.customers().at(customer).name == "Updated Tester", "edit");
    s.deny({"DEACTIVATE", customer});
    s.deny({"EDIT", customer, " ", "", "", "City"});
    s.deny({"REGISTER", "Test", "missing-at", "", "City"});
    s.deny({"REGISTER", "Test", "", "invalid", "City"});
    s.deny({"REGISTER", "Test", "", "", "City\nInjected"});
    s.deny({"REGISTER", S(200, 'x'), "", "", "City"});
    s.deny({"REGISTER"});
    s.deny({"UNKNOWN"});
    rejects([&] { s.bank.preview({"DEPOSIT", a, "1"}, "2026-02-29T00:00:00Z"); }, "invalid date");
    rejects([&] { s.bank.preview({"DEPOSIT", a, "1"}, "2026-02-28T24:00:00Z"); }, "invalid hour");
    s.deny({"ENABLE", a});
    s.deny({"OPEN", customer, "SAVINGS", "999.99"});
    s.deny({"OPEN", customer, "CHECKING", "499.99"});
    s.deny({"OPEN", customer, "UNKNOWN", "1000"});
    s.deny({"TRANSFER", a, a, "1"});
    s.deny({"TRANSFER", a, b, "1"});
    for (S amount : {"0", "-2", "1.001", "1e20", "NaN", "100xyz"})
        s.deny({"DEPOSIT", a, amount});
    s.perform({"OPEN", customer, "CHECKING", "1000"});
    const Account &savings = s.bank.account(a);
    const Account &checking = s.bank.account(b);
    require(savings.calculateInterest().p == 1000 && checking.calculateInterest().p == 0 &&
                !savings.calculateFee().p && checking.calculateFee().p == 1000,
            "virtual dispatch");
    s.perform({"FREEZE", a});
    s.deny({"DEPOSIT", a, "1"});
    s.deny({"WITHDRAW", a, "1"});
    s.deny({"TRANSFER", a, b, "1"});
    s.deny({"TRANSFER", b, a, "1"});
    s.deny({"INTEREST", a, "2026-02"});
    s.perform({"UNFREEZE", a});
    s.perform({"CLOSE", a});
    s.expect(a, 0);
    require(s.bank.account(a).status() == "CLOSED" && s.bank.ledger().back().amount.p == 200000,
            "closure settlement");
    s.deny({"DEPOSIT", a, "1"});
    s.deny({"UNFREEZE", a});
    s.perform({"CLOSE", b});
    s.perform({"DEACTIVATE", customer});
    s.deny({"OPEN", customer, "CHECKING", "1000"});
    s.perform({"ACTIVATE", customer});
    require(s.bank.customers().at(customer).active, "reactivation");
}

void financialCases() {
    Scenario savings("SAVINGS", "5000");
    savings.perform({"WITHDRAW", a, "1500"});
    savings.expect(a, 350000);
    savings.perform({"WITHDRAW", a, "2500"});
    savings.perform({"WITHDRAW", a, "500"});
    savings.expect(a, 50000);
    savings.deny({"WITHDRAW", a, "0.01"});

    Scenario checking("CHECKING", "1000");
    checking.deny({"WITHDRAW", a, "1000"});
    checking.perform({"WITHDRAW", a, "500"});
    checking.expect(a, 49000);
    require(checking.bank.ledger().back().fee.p == 1000, "checking fee");
    checking.perform({"WITHDRAW", a, "480"});
    checking.expect(a, 0);
    checking.perform({"DEPOSIT", a, "1000"});
    checking.perform({"ENABLE", a});
    checking.perform({"WITHDRAW", a, "5990"});
    checking.expect(a, -500000);
    checking.deny({"WITHDRAW", a, "0.01"});
    checking.deny({"DISABLE", a});
    checking.deny({"CLOSE", a});

    Scenario transfer("SAVINGS", "10000");
    transfer.perform({"OPEN", customer, "CHECKING", "5000"});
    transfer.perform({"TRANSFER", a, b, "2500"});
    transfer.expect(a, 750000);
    transfer.expect(b, 750000);
    transfer.perform({"REVERSE", transfer.bank.ledger().back().id, "Wrong amount"});
    transfer.perform({"INTEREST", a, "2026-02"});
    transfer.expect(a, 1005000);
    transfer.deny({"INTEREST", a, "2026-02"});
    transfer.perform({"WITHDRAW", b, "100"});
    transfer.perform({"DEPOSIT", a, "100"});

    Scenario reversal("SAVINGS", "10000");
    reversal.perform({"OPEN", customer, "CHECKING", "2000"});
    reversal.perform({"TRANSFER", a, b, "1000"});
    const auto original = reversal.bank.ledger().back().id;
    reversal.deny({"REVERSE", original, ""});
    reversal.perform({"FREEZE", b});
    reversal.deny({"REVERSE", original, "Recipient frozen"});
    reversal.perform({"UNFREEZE", b});
    reversal.perform({"REVERSE", original, "Wrong recipient"});
    reversal.expect(a, 1000000);
    reversal.expect(b, 200000);
    const auto &journal = reversal.bank.ledger();
    require(journal.size() == 4 && journal[2].id == original && journal.back().ref == original,
            "compensation");
    reversal.deny({"REVERSE", original, "Duplicate"});
    reversal.deny({"REVERSE", journal.back().id, "Nested"});

    Scenario spent("SAVINGS", "10000");
    spent.perform({"OPEN", customer, "CHECKING", "500"});
    spent.perform({"TRANSFER", a, b, "1000"});
    const auto spentId = spent.bank.ledger().back().id;
    spent.perform({"WITHDRAW", b, "1490"});
    spent.deny({"REVERSE", spentId, "Recipient already spent funds"});
    spent.expect(b, 0);
    spent.deny({"REVERSE", "TXN-00000001", "Opening"});
    spent.deny({"REVERSE", "TXN-99999999", "Absent"});

    Scenario round("SAVINGS", "1001");
    round.perform({"OPEN", customer, "SAVINGS", "10000"});
    round.perform({"INTEREST", "*", "2026-02"});
    round.expect(a, 100601);
    round.expect(b, 1005000);
    round.deny({"INTEREST", a, "2026-02"});
    round.deny({"INTEREST", a, "2026-01"});
    round.deny({"INTEREST", a, "2026-13"});
    Scenario batch("SAVINGS", "10000");
    batch.perform({"OPEN", customer, "SAVINGS", "90000000000000"});
    batch.deny({"INTEREST", "*", "2026-02"});
    batch.expect(a, 1000000);
    batch.perform({"INTEREST", a, "2026-02"});
    batch.expect(a, 1005000);
    Scenario full("CHECKING", "1000");
    full.perform({"OPEN", customer, "CHECKING", "90000000000000"});
    full.deny({"TRANSFER", a, b, "0.01"});
}

void randomized() {
    Scenario s("CHECKING", "1000");
    s.perform({"OPEN", customer, "CHECKING", "1000"});
    std::mt19937 rng(31337);
    I expected[2]{100000, 100000};
    const S ids[]{a, b};
    for (int i = 0; i < 200; ++i) {
        const auto src = rng() % 2, dst = 1 - src;
        const I amount = 1 + rng() % 2500;
        Args cmd{"TRANSFER", ids[src], ids[dst], std::to_string(amount)};
        if (expected[src] < amount * 100) {
            s.deny(cmd);
        } else {
            s.perform(cmd);
            expected[src] -= amount * 100;
            expected[dst] += amount * 100;
        }
        s.expect(a, expected[0]);
        s.expect(b, expected[1]);
    }
}
} // namespace

int main() try {
    moneyTests();
    lifecycle();
    financialCases();
    randomized();
    const auto fixture = vb::BankService::demo();
    checkJournal(fixture);
    const auto &overdrawn = fixture.account("ACC-000048");
    vb::require(overdrawn.availableOverdraft().p == 426000 &&
            overdrawn.availableWithdrawal().p == 425000, "Overdraft headroom and fee");
    for (auto id : {"ACC-000049", "ACC-000050"})
        vb::require(fixture.account(id).availableWithdrawal().p == 0 &&
                fixture.account(id).availableOverdraft().p == 0, "Inactive account access");
    std::cout
        << "Money, customer lifecycle, financial cases, randomized transfers and demo reconciled.\n";
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
