# Integration audit

The lead reviewed the arithmetic, service, stream repository, report generator, terminal and tests. Separate reviews are recorded in FINANCE_REVIEW.md and EVALUATION.md. This is an internal educational review.

## Findings and actions

- A balanced sum alone could hide a posting to the wrong internal account. Verification now checks the expected debit account, credit account, principal, fee and line count before summing entries. All suites passed after the change.
- Stable time order matters for statement opening balances. Commands now reject UTC timestamps earlier than the last event. Equal timestamps retain insertion order. If the system clock moves backward, correct it before further entries.
- The integer scaling algorithm separates quotient and remainder before multiplication. Even the most negative signed magnitude is handled without signed negation overflow. Independent half-up comparisons and boundary tests passed.
- The confirmation path saves the candidate before moving it into the live service. A blocked staging write preserved both balances. A rejected attempt can append diagnostics but cannot append a committed posting.
- The repository validates a checksum, then replays events and compares canonical fields. An inconsistent account field was rejected even with a recalculated checksum. This cannot authenticate maliciously rewritten data.
- The terminal and exported statements use actual journal records. The demo reconciled 281 transactions. A separate scripted exercise reconciled 285 after four changes.

## Residual risks

Plaintext files require a trusted local directory. Restoration reverts counters with the selected timeline. Large aggregates may exceed signed reporting limits and produce a checked error. Abrupt power loss, manual tampering, interactive resizing and terminal-specific color rendering remain outside verified coverage. See STORAGE.md for stale locks and recovery.
