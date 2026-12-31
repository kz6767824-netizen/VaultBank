# VaultBank phase 4.3

Muhammad Kashif Zulfiqar | FAST-NUCES | Progree | C++ Programming

## Implementation and review

Savings and checking accounts supply the annual rate, fee and floor through virtual methods. Available cash accounts for the fee and floor. Frozen and closed accounts expose no withdrawable funds. The console previews a candidate, requests confirmation and saves before issuing a receipt. Verification checks each posting and rebuilds balances before the dashboard reports success.

A non-EOF input failure could exit successfully. The console now reports failure and returns 1. A long rejection message and repeated statement descriptions were corrected. Full snapshot reads and candidate copies need memory proportional to history. Use trusted local files.

The other application's UI engineer independently reviewed this project. No unresolved high-severity or blocking code defects were reported. The integration review covered source changes, runtime output, automated tests and the demo fixtures.

## Verified example

The original 25 customers own 50 accounts. The 281 entries reconcile. Positive balances of PKR 367,661.06 less PKR 740.00 of overdrafts give PKR 366,921.06 net. A PKR 100 withdrawal costs PKR 110 with the fee. The transfer and reversal preserve total customer funds. April interest adds PKR 50.65 once. Repeating the period fails. The February-onward statement opens at PKR 10,377.13 and closes at PKR 10,180.19 after 285 total ledger entries.

Finance tests exercise the original acceptance cases, randomized transfers and reconstruction from postings. The demo rechecks debit and credit equality before displaying the ledger status.

## Evidence

[Tests and timings](TEST_RESULTS.md) | [Recorded output](screenshots/session.txt) | [Replay input](screenshots/input.txt)

[Statement](screenshots/report-1.html), [receipt](screenshots/report-2.html) and [reconciliation](screenshots/report-3.html)

The evidence uses redirected output. Interactive color, live resizing and printed pagination require a separate visual check. No PDF or leak certification is included.
