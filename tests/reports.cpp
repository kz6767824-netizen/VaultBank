#include "reports.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace vb;
namespace fs = std::filesystem;
int main() {
    auto b = BankService::demo();
    require(b.ledger().size() == 281, "Demo ledger size");
    b = b.preview({"REGISTER", "=SUM(1)<script>", "", "", "A&B"}, "2025-04-01T12:00:00Z");
    ReportGenerator r(b);
    Filter f;
    f.account = "ACC-000001";
    f.first = "2025-02-01";
    auto rows = r.history(f, true).front().rows;
    require(rows.at(0).at(5) == "PKR 10,377.13", "Incorrect opening balance");
    require(rows.back().at(2) == "Closing" && rows.back().at(5) == b.account(f.account).balance().str(),
            "Incorrect closing balance");
    f.first = "2099-01-01";
    auto quiet = r.history(f,true).front().rows;
    require(quiet.size() == 2 && quiet.front()[5] == quiet.back()[5], "Empty period balance");
    Table wide{"Long records", {"Name", "Amount"},
               {{S(90, 'x') + "\xE7\x95\x8C", "PKR 90,000,000,000,000.00"}}};
    for (size_t width : {60u,80u,100u,120u,160u}) {
        bool complete = false;
        for (const auto &line : render({wide}, width)) {
            require(line.size() <= width, "Card overflow");
            complete |= line.find(wide.rows.front()[1]) != S::npos;
        }
        require(complete, "Amount truncated");
    }
    auto root =
        fs::temp_directory_path() /
        ("vb-report-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    require(fs::create_directory(root), "Test directory");
    for (S format : {"csv", "html", "txt"}) {
        std::ifstream file(exportReport(r.customers("script", ""), root.string(), format));
        S content{std::istreambuf_iterator<char>(file), {}};
        require(!content.empty(), "Missing export");
        if (format == "csv")
            require(content.find("'=SUM") != S::npos, "CSV injection");
        if (format == "html")
            require(content.find("<script>") == S::npos && content.find("A&amp;B") != S::npos &&
                    content.find("A4") != S::npos && content.find("@media print") != S::npos,
                    "HTML escaping");
    }
    fs::remove_all(root);
    std::cout << "Reports verified\n";
}
