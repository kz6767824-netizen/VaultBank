# Task 3 evaluation

**PASS for the four official educational requirements.** This assessment compares the implementation against the assignment, the individual test checks and the local Debug and Release CTest logs. The evaluator also implemented the repository and storage tests. The account engine and terminal were reviewed independently of their authors.

| Requirement | Evidence | Result |
|---|---|---|
| Separate account classes | src/bank.cpp constructs SavingsAccount and CheckingAccount under a common abstract Account. The finance suite opens both. | PASS |
| Encapsulated access | include/bank.hpp keeps funds, state and overdraft private. The service provides read access and stages changes through preview. Rejection tests compare balances and ledger lengths. | PASS |
| Virtual calculations | The finance suite calls calculateFee and calculateInterest through base references. The underlying policies give different answers. | PASS |
| Stream-based flat-file history | src/storage.cpp writes events, transactions and posting lines, then checks replay. Storage tests reopen the files and reject inconsistent records even with a recomputed checksum. | PASS |

Both reviewed LastTest.log files recorded all four suites passing. Finance checks exact arithmetic, lifecycle rules and journal conservation. Storage covers failed transfer publication, competing sessions, restore and corruption. Reports checks the filtered opening balance and escaping. CLI starts the executable across three sessions and checks cancellation, reversal, exports and EOF. Benchmark is a separate executable outside CTest.

## Findings and scope

- No blocking issue found in the reviewed Task 3 paths. The terminal requests confirmation before saving and shows success after publication. Demo mode bypasses the ordinary repository.
- Interactive pagination, window resizing and color behavior are **NOT VERIFIED** by redirected CLI tests. Batch previews print each affected account without the report pager. Large batches may require scrollback.
- The staging failure test exercises a blocked write path. It does not simulate sudden power loss or a damaged disk. A lock left by an abrupt exit requires the procedure in STORAGE.md.
- Replaying the full history on save favors transparency over throughput. The checksum detects accidental changes only. Use fictional data in a trusted directory.
