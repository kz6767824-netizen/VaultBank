# Assignment traceability

| Official requirement | Implementation | Automated evidence | Demonstration |
|---|---|---|---|
| Inheritance | include/bank.hpp abstract Account and src/bank.cpp derived SavingsAccount and CheckingAccount | tests/finance.cpp lifecycle and tests/storage.cpp replay | Demo 2 then 2, query CUS-000001 and leave status blank. Compare types. |
| Encapsulation | Private funds, status and overdraft, read-only balance and status accessors. BankService applies validated changes in src/bank.cpp. | tests/finance.cpp failed-operation comparisons, tests/storage.cpp failed save | Freeze ACC-000001 via 3 then 3. Try 4 then inspect via 3 then 2. |
| Virtual calculations | calculateInterest, calculateFee, floor, opening and clone dispatch through Account | tests/finance.cpp lifecycle and financialCases | Reset demo, withdraw 100 from ACC-000002 and compare with ACC-000001. Preview month 2025-04 via 8. |
| Stream-based text history | src/storage.cpp uses ofstream, ifstream and fstream for snapshot and diagnostics | tests/storage.cpp, tests/cli.cmake | Use a fresh practice directory. Register, open, deposit, restart and choose 9 then 1. Inspect TX and POST in vault.txt. |

## Additional evidence

- Financial cases 1 to 10 and 12 to 15 are mapped in FINANCE_REVIEW.md. tests/storage.cpp covers restart in case 8 and rollback in case 11.
- src/reports.cpp and tests/reports.cpp cover carried balances, HTML escaping and spreadsheet-safe CSV. Try 9 then 1 and select html.
- src/ui.cpp and tests/cli.cmake exercise the compiled program. See USER_GUIDE.md for all menu paths and STORAGE.md for recovery.
- tests/benchmark.cpp measures bulk replay and reconciliation independently of storage. See ALGORITHMS.md for cost assumptions.

## Console acceptance

The presentation suite supplements the original tests. See [runtime evidence](TEST_RESULTS.md) and [limitations](PHASE_4_3_STATUS.md).
