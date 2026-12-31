#include "reports.hpp"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace vb {
using std::to_string;
namespace {
S lower(S s) {
    for (char &ch : s)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
bool matches(const S &filter, const S &field) { return filter.empty() || filter == field; }
struct Summary {
    Money in, out, transfers, interest, fees, reversals, total, largest;
    size_t count{};
    void add(const Transaction &t) {
        ++count;
        total = total + t.amount;
        largest = std::max(largest, t.amount);
        fees = fees + t.fee;
        if (t.type == "OPEN" || t.type == "DEPOSIT")
            in = in + t.amount;
        else if (t.type == "WITHDRAW" || t.type == "CLOSE")
            out = out + t.amount;
        else if (t.type == "TRANSFER")
            transfers = transfers + t.amount;
        else if (t.type == "INTEREST")
            interest = interest + t.amount;
        else if (t.type == "REVERSE")
            reversals = reversals + t.amount;
    }
};
Money mean(Money sum, size_t count) {
    require(count > 0 && count <= 2147483647, "Invalid count");
    return sum.scale(1, static_cast<int>(count));
}
Table flows() {
    return {"Activity by posting month (UTC)",
            {"Period", "Entries", "Cash in incl. opening", "Cash out incl. closure", "Transfers",
             "Interest", "Fees", "Reversals", "Largest", "Mean amount"},
            {}};
}
void append(Table &table, S month, const Summary &s) {
    table.add({month, to_string(s.count), s.in.str(), s.out.str(), s.transfers.str(), s.interest.str(),
               s.fees.str(), s.reversals.str(), s.count ? s.largest.str() : "-",
               s.count ? mean(s.total, s.count).str() : "-"});
}
} // namespace
Report ReportGenerator::customers(S query, S status) const {
    Table people{"Customer summary",
                 {"ID", "Name", "Status", "City", "Email", "Phone", "Joined", "Accounts", "Combined"},
                 {}};
    std::map<S, std::pair<size_t, Money>> sums;
    for (auto &[id, a] : bank.accounts()) {
        auto &sum = sums[a->owner];
        ++sum.first;
        sum.second = sum.second + a->balance();
    }
    for (auto &[id, c] : bank.customers()) {
        S state = c.active ? "ACTIVE" : "INACTIVE";
        if (!matches(status, state) || (id != query && lower(c.name).find(lower(query)) == S::npos))
            continue;
        auto [count, balance] = sums[id];
        people.add(
            {id, c.name, state, c.city, c.email, c.phone, c.time, to_string(count), balance.str()});
    }
    Report result{people};
    if (bank.customers().contains(query) && !people.rows.empty())
        result.push_back(accounts("", "", "", query).front());
    return result;
}
Report ReportGenerator::accounts(S id, S type, S status, S owner) const {
    Table list{"Accounts",
               {"ID", "Owner", "Type", "Status", "Balance", "Overdraft", "Floor", "Cash fee", "Opened",
                "Closed", "Available"},
               {}};
    for (auto &[key, a] : bank.accounts()) {
        if (matches(id, key) && matches(type, a->type()) && matches(status, a->status()) &&
            matches(owner, a->owner))
            list.add({key, a->owner, a->type(), a->status(), a->balance().str(),
                      a->overdraft() ? "Yes" : "No", a->floor().str(), a->calculateFee().str(),
                      a->opened, a->closed(), a->availableWithdrawal().str()});
    }
    return {list};
}
Report ReportGenerator::history(const Filter &f, bool statement) const {
    require(f.first.empty() || validDate(f.first), "Invalid first date");
    require(f.last.empty() || validDate(f.last), "Invalid last date");
    require(f.first.empty() || f.last.empty() || f.first <= f.last, "Dates out of order");
    require(!f.low || !f.high || *f.low <= *f.high, "Amounts out of order");
    if (statement)
        require(!f.account.empty() && !f.byAmount && f.type.empty() && f.transaction.empty() &&
                !f.low && !f.high, "Statements require an account and accept date filters only");
    if (!f.account.empty())
        bank.account(f.account);
    Table entries{"Transactions",
                  {"ID", "Posted", "Type", "Primary", "Destination", "Amount", "Fee", "Original",
                   "Reason", "Interest period"},
                  {}};
    Table lines{"Statement / " + f.account,
                {"ID", "Posted", "Description", "Debit", "Credit", "Balance", "Reference"},
                {}};
    std::vector<const Transaction *> selected;
    Money opening{};
    for (const auto &t : bank.ledger()) {
        if (!matches(f.account, t.from) && !matches(f.account, t.to))
            continue;
        S day = t.time.substr(0, 10);
        if (day < f.first) {
            opening = t.from == f.account ? t.after : t.toAfter;
            continue;
        }
        if ((!f.last.empty() && day > f.last) || !matches(f.type, t.type) ||
            !matches(f.transaction, t.id) || (f.low && t.amount < *f.low) ||
            (f.high && t.amount > *f.high))
            continue;
        selected.push_back(&t);
    }
    if (f.byAmount)
        std::stable_sort(selected.begin(), selected.end(),
                         [](auto a, auto b) { return a->amount < b->amount; });
    Money closing = opening;
    if (statement) {
        const auto &a = bank.account(f.account);
        lines.title += " / " + a.type() + " / " + a.owner + " / " + bank.customers().at(a.owner).name;
        lines.add({"-", f.first.empty() ? "Start" : f.first, "Opening", "", "", opening.str(), ""});
    }
    for (const auto *t : selected) {
        entries.add({t->id, t->time, t->type, t->from, t->to, t->amount.str(), t->fee.str(), t->ref,
                     t->reason, t->month});
        if (statement) {
            Money debit{}, credit{};
            for (const auto &p : t->lines)
                if (p.account == f.account) {
                    debit = debit + p.debit;
                    credit = credit + p.credit;
                }
            closing = t->from == f.account ? t->after : t->toAfter;
            S description = t->type;
            if (!t->to.empty())
                description += " / " + (t->from == f.account ? t->to : t->from);
            if (!t->month.empty())
                description += " / " + t->month;
            if (!t->reason.empty() && t->reason != t->type)
                description += " / " + t->reason;
            lines.add({t->id, t->time, description, debit.str(), credit.str(), closing.str(), t->ref});
        }
    }
    if (statement)
        lines.add({"-", f.last.empty() ? "Latest" : f.last, "Closing", "", "", closing.str(), ""});
    return {statement ? lines : entries};
}
Report ReportGenerator::receipt(const Transaction &t) const {
    Table details{"Receipt / " + t.id,
                  {"Field", "Value"},
                  {{"Posted", t.time},
                   {"Operation", t.type},
                   {"Amount", t.amount.str()},
                   {"Fee", t.fee.str()},
                   {"Account", t.from},
                   {"Before", t.before.str()},
                   {"After", t.after.str()}}};
    if (!t.to.empty()) {
        details.add({"Destination", t.to});
        details.add({"Prior destination", t.toBefore.str()});
        details.add({"Final destination", t.toAfter.str()});
    }
    if (!t.ref.empty())
        details.add({"Reference", t.ref});
    if (!t.reason.empty())
        details.add({"Description", t.reason});
    if (!t.month.empty())
        details.add({"Period", t.month});
    details.add({"Status", "COMMITTED"});
    Table posts{"Journal", {"Account", "Debit", "Credit"}, {}};
    for (auto &p : t.lines)
        posts.add({p.account, p.debit.str(), p.credit.str()});
    return {details, posts};
}
Report ReportGenerator::portfolio(bool dashboard, S month) const {
    std::map<S, Summary> months;
    Summary sum;
    if (!dashboard) for (auto &t : bank.ledger()) {
        S key = t.time.substr(0, 7);
        if (!matches(month, key))
            continue;
        months[key].add(t);
        sum.add(t);
    }
    auto activity = flows();
    if (!month.empty()) {
        append(activity, month, sum);
        return {activity};
    }
    size_t active = 0, frozen = 0, closed = 0, savings = 0, positive = 0, negative = 0;
    Money assets{}, debt{};
    std::vector<Money> balances;
    for (auto &item : bank.customers())
        if (item.second.active)
            ++active;
    for (auto &item : bank.accounts()) {
        auto &a = *item.second;
        if (a.status() == "FROZEN")
            ++frozen;
        if (a.status() == "CLOSED")
            ++closed;
        if (a.type() == "SAVINGS")
            ++savings;
        auto b = a.balance();
        balances.push_back(b);
        if (b.p > 0) {
            assets = assets + b;
            ++positive;
        }
        if (b.p < 0) {
            debt = debt - b;
            ++negative;
        }
    }
    auto n = balances.size(), c = bank.customers().size();
    Table overview{"Portfolio / all accounts",
                   {"Metric", "Value"},
                   {{"Customers", to_string(c)},
                    {"Active / inactive customers", to_string(active) + " / " + to_string(c - active)},
                    {"Total accounts", to_string(n)},
                    {"Active / frozen / closed", to_string(n - frozen - closed) + " / " +
                                                     to_string(frozen) + " / " + to_string(closed)},
                    {"Savings / checking", to_string(savings) + " / " + to_string(n - savings)},
                    {"Positive balances", assets.str()},
                    {"Outstanding overdrafts", debt.str()},
                    {"Net balances", (assets - debt).str()},
                    {"Transactions", to_string(bank.ledger().size())}}};
    if (n && !dashboard) {
        std::sort(balances.begin(), balances.end());
        overview.add({"Positive / zero / negative", to_string(positive) + " / " +
                                                        to_string(n - positive - negative) + " / " +
                                                        to_string(negative)});
        overview.add({"Average", mean(assets - debt, n).str()});
        overview.add({"Median", mean(balances[(n - 1) / 2] + balances[n / 2], 2).str()});
        overview.add({"Low", balances.front().str()});
        overview.add({"High", balances.back().str()});
    }
    if (dashboard) {
        bank.verify();
        overview.add({"Ledger", "RECONCILED"});
        Table recent{"Most recent", {"ID", "Type", "Amount"}, {}};
        for (auto i = bank.ledger().rbegin(); i != bank.ledger().rend() && recent.rows.size() < 3; ++i)
            recent.add({i->id, i->type, i->amount.str()});
        return {overview, recent};
    }
    for (const auto &[key, value] : months)
        append(activity, key, value);
    append(activity, "All", sum);
    return {overview, activity};
}
Report ReportGenerator::reconciliation() const {
    bank.verify();
    Table result{"Ledger verification",
                 {"Status", "Entries", "Accounts"},
                 {{"RECONCILED", to_string(bank.ledger().size()), to_string(bank.accounts().size())}}};
    Table checks{"Posting checks", {"Control", "Result"},
                 {{"Debits and credits", "Equal for each entry"},
                  {"Reconstructed balances", "Match stored balances"},
                  {"Transaction IDs", "Sequential"}}};
    Table audit{"Account controls", {"Time", "Action", "Account"}, {}};
    for (auto &e : bank.events()) {
        const S &v = e.args.at(0);
        if (v == "FREEZE" || v == "UNFREEZE" || v == "CLOSE" || v == "ENABLE" || v == "DISABLE")
            audit.add({e.time, v, e.args.at(1)});
    }
    return {result, checks, audit};
}
Args render(const Report &report, size_t width) {
    Args output;
    // For non-ASCII text use cards. A UTF-8 byte budget is conservative for
    // wide characters and wrapping never splits a multibyte sequence.
    width = std::max<size_t>(width, 8);
    auto wrap = [&](const S &value) {
        size_t start = 0;
        while (value.size() - start > width) {
            auto end = start + width;
            while (end > start && (static_cast<unsigned char>(value[end]) & 0xc0) == 0x80)
                --end;
            if (end == start)
                end = start + width;
            auto space = value.rfind(' ', end);
            if (space != S::npos && space > start)
                end = space;
            output.push_back(value.substr(start, end - start));
            start = end + (value[end] == ' ' ? 1u : 0u);
        }
        output.push_back(value.substr(start));
    };
    for (auto &table : report) {
        wrap("-- " + table.title + " --");
        if (table.rows.empty()) {
            output.push_back("No records.");
            continue;
        }
        std::vector<size_t> sizes(table.columns.size());
        size_t total = 0;
        bool ascii = true;
        for (size_t i = 0; i < sizes.size(); ++i) {
            sizes[i] = table.columns[i].size();
            for (auto &row : table.rows) {
                if (std::any_of(row.at(i).begin(), row.at(i).end(), [](unsigned char c){ return c >= 128; }))
                    ascii = false;
                sizes[i] = std::max(sizes[i], row.at(i).size());
            }
            total += sizes[i] + 2;
        }
        auto line = [&](const Args &row) {
            S s;
            for (size_t i = 0; i < sizes.size(); ++i) {
                S padding(sizes[i] - row[i].size(), ' ');
                bool right = row[i].starts_with("PKR") || row[i].starts_with("-PKR");
                s += (right ? padding + row[i] : row[i] + padding) + "  ";
            }
            output.push_back(s);
        };
        if (ascii && total <= width) {
            line(table.columns);
            for (auto &row : table.rows)
                line(row);
        } else {
            for (auto &row : table.rows) {
                for (size_t i = 0; i < sizes.size(); ++i)
                    if (!row[i].empty())
                        wrap(table.columns[i] + ": " + row[i]);
                output.emplace_back();
            }
        }
    }
    return output;
}
namespace {
S html(const S &value) {
    S s;
    for (char c : value) {
        switch (c) {
        case '<':
            s += "&lt;";
            break;
        case '>':
            s += "&gt;";
            break;
        case '&':
            s += "&amp;";
            break;
        case '"':
            s += "&quot;";
            break;
        case 39:
            s += "&#39;";
            break;
        default:
            s += c;
        }
    }
    return s;
}
S csv(S value) {
    auto first = value.find_first_not_of(" \r\n\t");
    if (first != S::npos && S("=+-@").find(value[first]) != S::npos)
        value.insert(0, "'");
    S s = "\"";
    for (char c : value) {
        if (c == '"')
            s += c;
        s += c;
    }
    return s + "\"";
}
} // namespace
S exportReport(const Report &report, S directory, S format) {
    namespace fs = std::filesystem;
    require(format == "txt" || format == "csv" || format == "html", "Choose txt, csv or html");
    fs::create_directories(directory);
    fs::path folder;
    for (int i = 1; i <= 100000; ++i) {
        folder = fs::path(directory) / ("report-" + to_string(i));
        if (fs::create_directory(folder))
            break;
        require(i < 100000, "Export directory full");
    }
    auto path = folder / ("VaultBank." + format);
    std::ofstream out(path);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    if (format == "txt") {
        out << "VaultBank | Educational simulation\n";
        for (auto &line : render(report, 120))
            out << line << '\n';
    } else {
        bool web = format == "html";
        if (web)
            out << R"(<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>VaultBank | Educational simulation</title>
<style>
body{margin:3rem auto;max-width:76rem;padding:0 4%;font:14px/1.5 system-ui,sans-serif;color:#143149;
font-variant-numeric:tabular-nums;overflow-wrap:anywhere}
header{border-top:5px solid #06675f;padding-top:1em;letter-spacing:.08em;font-weight:700;color:#06675f}
h1{font-size:2em;margin:.4em 0}h2{font-size:1.25em;margin:1.6em 0 .5em;color:#075e56}
table{width:100%;border-collapse:collapse}th,td{padding:.55em;border-bottom:1px solid #b9cecc;text-align:left}
th{background:#e0f1ef}tbody tr:nth-child(even){background:#f5f8fa}
.num{text-align:right}footer{border-top:1px solid;margin-top:2em;padding-top:.7em;font-size:.9em}
@page{size:A4 landscape;margin:13mm}
@media print{body{margin:0;padding:0;font-size:9pt}*{color:black!important;background:white!important}
th,td{padding:.35em}tr{break-inside:avoid}thead{display:table-header-group}h2,thead,header{break-after:avoid}}
</style></head><body><header>VAULTBANK &middot; EDUCATIONAL SIMULATION</header>
<h1>Financial records</h1>Fictional data only &middot; Pakistani rupees (PKR) &middot; Posting times in UTC)";
        auto row = [&](const Args &values, bool header) {
            if (web)
                out << "<tr>";
            bool first = true;
            for (auto &value : values) {
                if (web) {
                    bool amount = value.starts_with("PKR ") || value.starts_with("-PKR ");
                    bool numeric = !value.empty() && value.find_first_not_of("0123456789") == S::npos;
                    out << (header ? "<th>" : amount || numeric ? "<td class=num>" : "<td>")
                        << html(value) << (header ? "</th>" : "</td>");
                } else
                    out << (first ? "" : ",") << csv(value);
                first = false;
            }
            out << (web ? "</tr>" : "") << '\n';
        };
        for (auto &t : report) {
            if (web)
                out << "<h2>" << html(t.title) << "</h2><table><thead>";
            else if (report.size() > 1)
                out << csv(t.title) << '\n';
            row(t.columns, true);
            if (web)
                out << "</thead><tbody>";
            for (auto &r : t.rows)
                row(r, false);
            if (web) {
                if (t.rows.empty())
                    out << "<tr><td colspan=\"" << t.columns.size() << "\">No records.</td></tr>";
                out << "</tbody></table>";
            }
        }
        if (web)
            out << "<footer>VaultBank &middot; For classroom use only.</footer></body></html>";
    }
    out.close();
    return path.string();
}
} // namespace vb
