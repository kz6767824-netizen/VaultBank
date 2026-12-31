#include "bank.hpp"
#include <chrono>
#include <iostream>
using namespace vb;
int main() {
    for (int count : {10000, 25000}) {
        std::vector<Event> events;
        auto add = [&](Args args) { events.push_back({"2025-01-01T00:00:00Z", args}); };
        for (int i = 0; i < 1000; ++i) {
            add({"REGISTER", "Sample " + std::to_string(i), "", "", "City"});
            add({"OPEN", "CUS-" + std::to_string(1000001 + i).substr(1), "CHECKING", "500"});
        }
        for (int i = 1000; i < count; ++i)
            add({"DEPOSIT", "ACC-" + std::to_string(1000001 + i % 1000).substr(1), "1"});
        using clock = std::chrono::steady_clock;
        auto start = clock::now();
        auto bank = BankService::replay(events);
        auto split = clock::now();
        bank.verify();
        auto end = clock::now();
        std::cout << bank.customers().size() << " customers " << bank.ledger().size()
                  << " entries. Replay including verification "
                  << std::chrono::duration_cast<std::chrono::milliseconds>(split - start).count()
                  << " ms. Reverify "
                  << std::chrono::duration_cast<std::chrono::milliseconds>(end - split).count()
                  << " ms\n";
    }
}
