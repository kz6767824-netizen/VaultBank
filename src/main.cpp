#include "bank.hpp"
#include <filesystem>
#include <iostream>
using namespace vb;
int main(int argc, char **argv) try {
    bool demo = false, color = true;
    S dir = "data";
    for (int i = 1; i < argc; ++i) {
        S option = argv[i];
        if (option == "--demo")
            demo = true;
        else if (option == "--no-color")
            color = false;
        else if (option == "--version") {
            std::cout << "VaultBank 1.0.0\n";
            return 0;
        } else if (option == "--help") {
            std::cout << "VaultBank educational simulation\nVaultBank [--demo] [--data-dir path] "
                         "[--no-color] [--version] [--help]\n";
            return 0;
        } else if (option == "--data-dir" && i + 1 < argc) {
            dir = argv[++i];
            require(!dir.empty() && !dir.starts_with("--"), "Expected data directory");
        } else
            throw std::runtime_error("Unknown or incomplete option. See --help.");
    }
    if (demo) {
        auto bank = BankService::demo();
        return run(bank, nullptr, "demo-exports", color);
    }
    FileRepository repo(dir);
    BankService bank;
    try {
        bank = repo.load();
    } catch (const std::exception &e) {
        std::cerr << e.what()
                  << "\nRecovery replaces current data. Type RESTORE PREVIOUS or RESTORE BACKUP to "
                     "confirm, otherwise exit.\n";
        S answer;
        if (!std::getline(std::cin, answer) ||
            (answer != "RESTORE PREVIOUS" && answer != "RESTORE BACKUP"))
            return 2;
        bank = repo.restore(answer == "RESTORE PREVIOUS");
    }
    return run(bank, &repo, (std::filesystem::path(dir) / "exports").string(), color);
} catch (const std::exception &e) {
    std::cerr << "VaultBank: " << e.what() << '\n';
    return 1;
}
