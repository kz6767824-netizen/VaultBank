# Reading the ledger

A customer deposit is a liability of the simulated bank. Credits increase the customer's signed balance and debits reduce it. A negative checking balance represents approved borrowing. System accounts are posting labels and are excluded from customer balance reports.

| Operation | Debit | Credit |
|---|---|---|
| Opening or deposit | Cash | Customer |
| Withdrawal | Customer for amount plus fee | Cash for principal and FeeIncome for fee when due |
| Transfer | Source | Destination |
| Reversal | Original destination | Original source |
| Interest | InterestExpense | Savings account |
| Positive settlement | Customer | Cash |

For a checking withdrawal of PKR 500, the customer debit is 51,000 paisas. Cash receives a credit of 50,000 and FeeIncome receives 1,000. The journal records one transaction. From PKR 1,000 the customer reaches PKR 490. Cash-flow reports separate the fee from cash paid.

~~~mermaid
flowchart TD
  A[Parse positive transfer] --> B{Distinct active accounts?}
  B -->|No| X[Discard candidate]
  B -->|Yes| C{Source above or at floor?}
  C -->|No| X
  C -->|Yes| D{Destination within limit?}
  D -->|No| X
  D -->|Yes| E[Record both legs with one ID]
  E --> F[Reconcile and request confirmation]
  F --> G[Persist before publishing]
~~~

Verification rebuilds customer balances from zero while checking contiguous IDs, previous balances, leg identities, direction, fee count and debit-credit equality. The destination delta must equal the source reduction. The repository additionally replays all events and compares every serialized field. A status-only change has no journal amount. UTC timestamps cannot decrease and equal timestamps follow insertion order.
