# Algorithms and costs

Let C be customers, A accounts, T transactions, E events and B serialized bytes. Input fields and posting counts are bounded. Ordered maps give deterministic traversal and logarithmic lookup.

| Task | Time | Additional space |
|---|---|---|
| Parse money | O(input length) | O(1) |
| Find customer or account by key | O(log C) or O(log A) | O(1) |
| Partial name search including summaries | O(C + A log C + C log C) for bounded names | O(C + A) |
| Reversal lookup | O(T) plus set insertion O(log T) | O(1) per reference |
| Reconcile | O(T log A + A log C) | O(A) |
| Filter history | O(T) plus O(T log T) for typical stable amount sort | O(T) |
| Median | O(A log A) | O(A) |
| Preview | Full state copy plus operation and reconciliation | O(C + A + E + T) |

Batch interest scans all accounts and uses ordered period lookups. Saving streams O(B) bytes and replays both new and previous histories. Replay also pays for each command. Many reversals or repeated account scans can make replay quadratic. Repeated individual saves over a growing history cost much more than the bulk benchmark. Staging and verification use multiple full snapshots in memory. A production-scale system would need different storage and indexing.
