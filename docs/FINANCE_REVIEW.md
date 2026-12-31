# Financial review

The finance reviewer inspected the implementation of BankService in src/bank.cpp independently of its author and exercised it with tests/finance.cpp. The reviewer also wrote Money, so the arithmetic implementation should receive a second reading by the integrator.

## Evidence

A standalone Windows x64 MSVC C++20 build using /O2 /W4 /permissive- /utf-8 ran the finance executable successfully. The tests throw on mismatches even in a Release build. They use a fixed UTC instant and fictional customers. This review covers in-memory behavior. See TEST_RESULTS.md for separate storage, restart and user interface verification.

| Cases | Observations |
| --- | --- |
| 1, 12 | 10 plus 20 paisas gave exactly 30. The PKR 1,001.00 snapshot earned PKR 5.01. All integer inputs from 0 through 200,000 paisas matched the simplified independent formula (p + 100) / 200 using integer division. |
| 2, 3 | A PKR 1,500 withdrawal left PKR 3,500. The floor allowed PKR 500 remaining and rejected the next paisa. |
| 4, 5, 9 | A PKR 500 withdrawal left PKR 490 after fee. A full-balance withdrawal failed. Approved overdraft reached negative PKR 5,000 exactly and rejected further withdrawal. |
| 6, 10 | The transfer produced two PKR 7,500 balances. A separate reversal recovered PKR 10,000 and PKR 2,000 with a new reference. Duplicate, nested, frozen, unfunded and missing-reason corrections failed. |
| 7, 8 | PKR 10,000 earned PKR 50 once. Repeat processing failed in memory. An overflowing batch preserved earlier accounts and their period eligibility. |
| 13, 14 | Frozen accounts rejected deposits, withdrawals and both transfer directions. Closure paid PKR 2,000 and marked the zero-balance account closed. |
| 15 | A separate integer accumulator reconstructed every customer balance from posting lines and compared entry sums with amount plus fee. This ran for mixed operations, 200 deterministic transfer attempts and the demo. |

Case 11 and the restart part of case 8 require the file repository suite.

## Findings and scope

- Both transfer legs are validated within a disposable candidate. Overflow at the destination left the original source, destination and ledger unchanged.
- Interest periods are operator-selected simulation labels. Selection of the correct snapshot month is the operator's responsibility. There is no daily accrual or external time authority.
- The independent accumulator is limited to these bounded fixtures. It checks sums and customer balances. A balanced journal alone cannot prove business intent or the authenticity of records.
- Historical replay depends on the policies attached to the storage version. A future policy change requires a compatible reader or an explicit migration. Altering the constants in place could invalidate existing files.
- No discrepancy was found in the exercised numerical cases. This is an educational code review, not financial certification.
