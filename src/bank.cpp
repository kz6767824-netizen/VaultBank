#include "bank.hpp"
#include <algorithm>
#include <cctype>
namespace vb {
namespace {
constexpr Money limit{9000000000000000LL};
class SavingsAccount final : public Account {
public:
    using Account::Account;
    S type() const override { return "SAVINGS"; }
    int annualBasisPoints() const override { return 600; }
    Money calculateInterest() const override { return balance().scale(annualBasisPoints(), 120000); }
    Money calculateFee() const override { return {}; }
    Money floor() const override { return {50000}; }
    Money opening() const override { return {100000}; }
    std::unique_ptr<Account> clone() const override { return std::make_unique<SavingsAccount>(*this); }
};
class CheckingAccount final : public Account {
    static constexpr Money overdraftLimit{500000};

public:
    using Account::Account;
    S type() const override { return "CHECKING"; }
    int annualBasisPoints() const override { return 0; }
    Money calculateInterest() const override { return {}; }
    Money calculateFee() const override { return {1000}; }
    Money floor() const override { return overdraft() ? Money{} - overdraftLimit : Money{}; }
    Money opening() const override { return {50000}; }
    std::unique_ptr<Account> clone() const override { return std::make_unique<CheckingAccount>(*this); }
};
S identifier(S prefix, size_t n, size_t width = 6) {
    auto digits = std::to_string(n);
    require(digits.size() <= width, "Identifier space exhausted");
    return prefix + "-" + S(width - digits.size(), '0') + digits;
}
bool present(const S &s) { return s.find_first_not_of(' ') != S::npos; }
void checkTime(const S &t) {
    require(t.size() == 20 && validDate(t.substr(0, 10)) && t[10] == 'T' && t[13] == ':' &&
                t[16] == ':' && t[19] == 'Z',
            "Invalid UTC timestamp");
    for (size_t i : {11u, 14u, 17u}) {
        S part = t.substr(i, 2);
        require(part.find_first_not_of("0123456789") == S::npos && part < (i == 11 ? "24" : "60"),
                "Invalid clock");
    }
}
} // namespace
Money Account::availableWithdrawal() const {
    if (state != "ACTIVE")
        return {};
    return std::clamp(funds - floor() - calculateFee(), Money{}, limit);
}
Money Account::availableOverdraft() const {
    if (!od || state != "ACTIVE")
        return {};
    return std::min(funds, Money{}) - floor();
}
BankService::BankService(const BankService &b)
    : cs(b.cs), tx(b.tx), log(b.log), reversed(b.reversed), periods(b.periods) {
    for (auto &[id, a] : b.ac)
        ac.emplace(id, a->clone());
}
const Account &BankService::account(S id) const {
    require(ac.contains(id), "Unknown account");
    return *ac.at(id);
}
BankService BankService::preview(const Args &args, S time) const {
    BankService candidate(*this);
    candidate.apply(args, time);
    candidate.verify();
    return candidate;
}
// Called only on private candidates, replay buffers and fixture builders.
void BankService::apply(const Args &v, S time) {
    checkTime(time);
    require(log.empty() || time >= log.back().time, "Clock precedes latest event");
    static const std::map<S, size_t> arity = {
        {"REGISTER", 5}, {"EDIT", 6},     {"ACTIVATE", 2}, {"DEACTIVATE", 2}, {"OPEN", 4},
        {"FREEZE", 2},   {"UNFREEZE", 2}, {"ENABLE", 2},   {"DISABLE", 2},    {"CLOSE", 2},
        {"DEPOSIT", 3},  {"WITHDRAW", 3}, {"TRANSFER", 4}, {"INTEREST", 3},   {"REVERSE", 3}};
    require(!v.empty() && arity.contains(v.front()) && arity.at(v.front()) == v.size(),
            "Invalid command fields");
    for (auto &s : v)
        require(s.size() <= 160 &&
                    std::none_of(s.begin(), s.end(), [](unsigned char c) { return c < 32 || c == 127; }),
                "Invalid or oversized field");
    const S &op = v[0];
    log.push_back({time, v});
    if (op == "REGISTER" || op == "EDIT") {
        size_t i = v.size() - 4;
        const auto &name = v[i], &email = v[i + 1], &phone = v[i + 2], &city = v[i + 3];
        require(present(name) && present(city), "Name and city required");
        auto at = email.find('@');
        require(email.empty() || (at != S::npos && at > 0 && at + 1 < email.size() &&
                                  at == email.rfind('@') && email.find(' ') == S::npos),
                "Invalid email");
        require(phone.empty() || (phone.size() <= 30 && phone.find_first_of("0123456789") != S::npos &&
                                  phone.find_first_not_of("+0123456789 ()-") == S::npos),
                "Invalid phone");
        if (op == "REGISTER") {
            S id = identifier("CUS", cs.size() + 1);
            cs.emplace(id, Customer{id, name, email, phone, city, time});
        } else {
            require(cs.contains(v[1]), "Unknown customer");
            auto &c = cs.at(v[1]);
            c.name = name;
            c.email = email;
            c.phone = phone;
            c.city = city;
        }
        return;
    }
    if (op == "ACTIVATE" || op == "DEACTIVATE") {
        require(cs.contains(v[1]), "Unknown customer");
        auto &c = cs.at(v[1]);
        require(c.active == (op == "DEACTIVATE"), "Customer already in requested state");
        if (c.active)
            for (auto &[id, a] : ac)
                require(a->owner != c.id || a->status() == "CLOSED", "Close customer accounts first");
        c.active = !c.active;
        return;
    }
    auto get = [&](const S &id) -> Account & {
        require(ac.contains(id), "Unknown account");
        return *ac.at(id);
    };
    auto post = [&](Account &a, Money amount, Account *b = nullptr, S ref = "", S reason = "") {
        if (a.state != "ACTIVE")
            throw std::runtime_error(a.id + " is " + a.state);
        if (b && b->state != "ACTIVE")
            throw std::runtime_error("Destination " + b->id + " is " + b->state);
        require(&a != b, "Choose a different destination");
        require(amount.p > 0 && amount <= limit, "Positive amount within limit required");
        Transaction t{};
        t.id = identifier("TXN", tx.size() + 1, 8);
        t.time = time;
        t.type = op;
        t.from = a.id;
        t.amount = amount;
        t.reason = reason.empty() ? op : reason;
        t.ref = ref;
        if (op == "INTEREST")
            t.month = v[2];
        if (op == "WITHDRAW")
            t.fee = a.calculateFee();
        bool credit = op == "DEPOSIT" || op == "OPEN" || op == "INTEREST";
        t.before = a.funds;
        t.after = credit ? a.funds + amount : a.funds - amount - t.fee;
        require(t.after <= limit, "Balance exceeds limit");
        require(op == "CLOSE" ? t.after.p == 0 : t.after >= a.floor(),
                a.od ? "Overdraft limit exceeded including fees" :
                a.floor().p ? "Minimum balance violation" : "Insufficient funds including fees");
        if (b) {
            t.to = b->id;
            t.toBefore = b->funds;
            t.toAfter = b->funds + amount;
            require(t.toAfter <= limit, "Destination exceeds balance limit");
        }
        t.lines.push_back(
            {credit ? (op == "INTEREST" ? "InterestExpense" : "Cash") : a.id, amount + t.fee, {}});
        t.lines.push_back({credit ? a.id : (b ? b->id : "Cash"), {}, amount});
        if (t.fee.p)
            t.lines.push_back({"FeeIncome", {}, t.fee});
        a.funds = t.after;
        if (b)
            b->funds = t.toAfter;
        tx.push_back(std::move(t));
    };
    if (op == "OPEN") {
        require(cs.contains(v[1]) && cs.at(v[1]).active, "Active customer required");
        S id = identifier("ACC", ac.size() + 1);
        if (v[2] == "SAVINGS")
            ac[id] = std::make_unique<SavingsAccount>(id, v[1], time);
        else {
            require(v[2] == "CHECKING", "Unknown account type");
            ac[id] = std::make_unique<CheckingAccount>(id, v[1], time);
        }
        Money m = Money::parse(v[3]);
        require(m >= get(id).opening(), "Opening minimum " + get(id).opening().str());
        post(get(id), m);
        return;
    }
    if (op == "INTEREST") {
        require(v[2].size() == 7 && validDate(v[2] + "-01"), "Use YYYY-MM");
        bool any = false;
        for (auto &[id, a] : ac) {
            if (v[1] != "*" && v[1] != id)
                continue;
            if (a->type() != "SAVINGS" || a->state != "ACTIVE" || periods[id] >= v[2])
                continue;
            periods[id] = v[2];
            any = true;
            Money m = a->calculateInterest();
            if (m.p)
                post(*a, m);
        }
        require(any, "No eligible savings account or duplicate period");
        return;
    }
    if (op == "REVERSE") {
        require(present(v[2]), "Reversal reason required");
        auto it = std::find_if(tx.begin(), tx.end(), [&](auto &t) { return t.id == v[1]; });
        require(it != tx.end() && it->type == "TRANSFER", "Only original transfers can be reversed");
        require(reversed.insert(v[1]).second, "Transfer already reversed");
        post(get(it->to), it->amount, &get(it->from), v[1], v[2]);
        return;
    }
    auto &a = get(v[1]);
    if (op == "UNFREEZE") {
        require(a.state == "FROZEN", "Frozen account required");
        a.state = "ACTIVE";
        return;
    }
    if (a.state != "ACTIVE")
        throw std::runtime_error(a.id + " is " + a.state);
    if (op == "FREEZE")
        a.state = "FROZEN";
    else if (op == "ENABLE" || op == "DISABLE") {
        require(a.type() == "CHECKING" && a.od == (op == "DISABLE"),
                "Check account type and overdraft setting");
        require(a.funds.p >= 0, "Repay overdraft first");
        a.od = !a.od;
    } else if (op == "CLOSE") {
        require(a.funds.p >= 0, "Repay overdraft first");
        if (a.funds.p)
            post(a, a.funds);
        a.state = "CLOSED";
        a.end = time;
    } else if (op == "TRANSFER") {
        require(ac.contains(v[2]), "Invalid destination account");
        post(a, Money::parse(v[3]), &get(v[2]));
    } else
        post(a, Money::parse(v[2]));
}

void BankService::verify() const {
    std::map<S, Money> balances;
    size_t n = 0;
    for (const auto &t : tx) {
        require(t.id == identifier("TXN", ++n, 8) && t.amount.p > 0 && ac.contains(t.from),
                "Invalid transaction");
        require(balances[t.from] == t.before, "Opening balance mismatch");
        bool pair = t.type == "TRANSFER" || t.type == "REVERSE";
        require(pair == !t.to.empty(), "Missing transfer leg");
        if (pair)
            require(t.to != t.from && ac.contains(t.to) && balances[t.to] == t.toBefore,
                    "Destination mismatch");
        bool incoming = t.type == "OPEN" || t.type == "DEPOSIT" || t.type == "INTEREST";
        Money expectedFee = t.type == "WITHDRAW" ? account(t.from).calculateFee() : Money{};
        require(t.fee == expectedFee && t.lines.size() == (expectedFee.p ? 3u : 2u),
                "Unexpected fee or posting count");
        S debitAccount = incoming ? (t.type == "INTEREST" ? "InterestExpense" : "Cash") : t.from;
        S creditAccount = incoming ? t.from : (pair ? t.to : "Cash");
        require(t.lines[0].account == debitAccount && t.lines[0].debit == t.amount + t.fee &&
                    t.lines[1].account == creditAccount && t.lines[1].credit == t.amount,
                "Incorrect journal legs");
        Money dr{}, cr{}, fees{};
        for (const auto &line : t.lines) {
            require((line.debit.p > 0 && line.credit.p == 0) || (line.credit.p > 0 && line.debit.p == 0),
                    "Invalid posting");
            dr = dr + line.debit;
            cr = cr + line.credit;
            if (line.account == "FeeIncome")
                fees = fees + line.credit;
            else if (line.account != "Cash" && line.account != "InterestExpense") {
                require(ac.contains(line.account), "Unknown posting");
                auto &balance = balances[line.account];
                balance = balance + line.credit - line.debit;
            }
        }
        require(dr == cr && dr == t.amount + t.fee && fees == t.fee && balances[t.from] == t.after,
                "Journal mismatch");
        if (pair)
            require(balances[t.to] == t.toAfter && t.toAfter - t.toBefore == t.amount &&
                        t.before - t.after == t.amount,
                    "Transfer mismatch");
    }
    for (auto &[id, a] : ac) {
        require(cs.contains(a->owner) && balances[id] == a->balance(), "Unreconciled account");
        require(a->state == "CLOSED" ? a->funds.p == 0
                                     : (cs.at(a->owner).active && a->funds >= a->floor()),
                "Invalid account state");
    }
}
BankService BankService::replay(const std::vector<Event> &events) {
    BankService result;
    for (auto &e : events)
        result.apply(e.args, e.time);
    result.verify();
    return result;
}
BankService BankService::demo() {
    BankService b;
    S date = "2025-01-02T12:00:00Z";
    auto add = [&](Args args) { b.apply(args, date); };
    for (size_t i = 1; i <= 25; ++i) {
        S c = identifier("CUS", i);
        add({"REGISTER", "Fictional Member " + std::to_string(i), "", "", i % 2 ? "Lahore" : "Karachi"});
        add({"OPEN", c, "SAVINGS", std::to_string(10000 + i * 200)});
        add({"OPEN", c, "CHECKING", "2000"});
    }
    for (int m = 1; m <= 3; ++m) {
        S month = "2025-0" + std::to_string(m);
        date = month + "-15T12:00:00Z";
        for (size_t i = 1; i <= 25; ++i) {
            add({"WITHDRAW", identifier("ACC", i * 2), "100"});
            add({"DEPOSIT", identifier("ACC", i * 2 - 1), "125.50"});
        }
        add({"TRANSFER", "ACC-000001", "ACC-000002", "300"});
        if (m == 1)
            add({"REVERSE", b.tx.back().id, "Wrong destination"});
        date = month + "-28T18:00:00Z";
        add({"INTEREST", "*", month});
    }
    add({"ENABLE", "ACC-000048"});
    add({"WITHDRAW", "ACC-000048", "2400"});
    add({"FREEZE", "ACC-000049"});
    add({"CLOSE", "ACC-000050"});
    b.verify();
    return b;
}
} // namespace vb
