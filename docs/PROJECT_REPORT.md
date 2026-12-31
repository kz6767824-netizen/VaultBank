# VaultBank | Encapsulated Virtual Ledger Banking Engine

**Muhammad Kashif Zulfiqar**  
FAST-NUCES | Progree | C++ Programming | Task 3

## Abstract

VaultBank demonstrates how object-oriented design can enforce distinct financial rules while keeping a verifiable, persistent history. The educational simulation uses fictional customers, virtual account calculations, exact PKR amounts and a double-entry journal. It runs locally without a database server.

## Problem and objectives

An editable balance alone cannot explain how an account reached its current value. Separate writes for each leg of a transfer also risk leaving an incomplete payment. The project must answer three questions for each change. Is the operation permitted for this account? Can every paisa be explained? Will restarting the application produce the same answer?

## Design and implementation

The abstract account stores its own private balance. Savings and checking implement the same virtual interface with different floors, fees and interest. The service owns accounts through smart pointers and obtains product rules by dynamic dispatch. A customer may own multiple accounts. Stable identifiers link records without exposing mutable ownership.

For example, a checking customer with PKR 1,000 can withdraw PKR 990. The service adds PKR 10 before checking the floor. A customer debit of PKR 1,000 balances the cash and fee credits. A request for PKR 1,000 would fail without overdraft. No rejected request affects a financial total.

A prospective change runs against a copy. The service validates postings and reconstructs balances. After confirmation, the file layer serializes a complete text snapshot and replays the staged events. Only a successful replacement permits publication. Each receipt therefore identifies an actual accepted change. A correction to an eligible transfer creates another entry referencing the original.

## Evaluation

The independent accumulator in the finance tests compares journal-derived balances with the service. Tests exercise exact paisa boundaries, interest rounding, duplicate protection after restart, corruption and failed saves. Scripted sessions drive the real executable through registration, withdrawals, transfers, cancellation, correction and export. See TEST_RESULTS.md for measurements.

The three-month demo produces 281 entries for 50 accounts. Positive balances of PKR 367,661.06 less borrowing of PKR 740.00 give net customer balances of PKR 366,921.06. The result reconciles from posting lines. Internal transfers and their reversals have no effect on net cash.

## Discussion and conclusion

Full snapshots simplify inspection and recovery for coursework. They increase memory use and save latency as history grows. This project does not provide real banking security, regulatory controls or fault tolerance against sudden power loss. A larger implementation could use indexed persistence and versioned policy migrations. The key result is a reproducible link between an account-specific rule, a balanced transaction and a readable history.

## Demonstration results

The original 25 customers own 50 accounts. The 281 entries reconcile. Positive balances of PKR 367,661.06 less PKR 740.00 of overdrafts give PKR 366,921.06 net. A PKR 100 withdrawal costs PKR 110 with the fee. The transfer and reversal preserve total customer funds. April interest adds PKR 50.65 once. Repeating the period fails. The February-onward statement opens at PKR 10,377.13 and closes at PKR 10,180.19 after 285 total ledger entries.

Finance tests exercise the original acceptance cases, randomized transfers and reconstruction from postings. The demo rechecks debit and credit equality before displaying the ledger status.
