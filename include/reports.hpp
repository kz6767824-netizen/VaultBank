#pragma once
#include "bank.hpp"
#include <optional>

namespace vb {
struct Table {
    S title;
    Args columns;
    std::vector<Args> rows;
    void add(Args row) { rows.push_back(std::move(row)); }
};
using Report = std::vector<Table>;
struct Filter {
    S account, transaction, type, first, last;
    std::optional<Money> low, high;
    bool byAmount = false;
};
class ReportGenerator {
    const BankService &bank;

public:
    explicit ReportGenerator(const BankService &source) : bank(source) {}
    Report customers(S query, S status) const;
    Report accounts(S id, S type, S status, S owner = {}) const;
    Report history(const Filter &criteria, bool statement = false) const;
    Report receipt(const Transaction &tx) const;
    Report portfolio(bool dashboard = false, S month = {}) const;
    Report reconciliation() const;
};
Args render(const Report &, size_t width);
S exportReport(const Report &, S directory, S format);
} // namespace vb
