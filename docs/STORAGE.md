# Storage and recovery

Use one trusted, writable local directory for each fictional dataset. Never use personal records. Files are clear text. Protect the directory with normal OS permissions. Avoid network shares and concurrent external edits.

## Format version 1

The authoritative file is **vault.txt**. Its header is VAULTBANK 1 PKR-PAISA. Each LF-terminated record uses space-separated fields. Quoted strings use C++ std::quoted with double quotes and backslash escaping. An empty quoted field represents an absent value. Control characters including embedded newlines are rejected at entry. Timestamps use UTC with second precision. Event order breaks timestamp ties. Monetary columns in materialized records are signed base-10 integer paisas. Input commands retain the original decimal strings.

| Record | Fields in order |
|---|---|
| EVENT | Timestamp, verb and arguments as defined in include/bank.hpp. Includes status changes |
| COUNTS | Customer, account and transaction counts. Each next sequence number equals count plus one |
| CUSTOMER | ID, created, active flag, name, email, phone, city |
| ACCOUNT | ID, customer, type, opened, state, overdraft flag, balance, closed |
| INTEREST | Account, latest processed month |
| TX | ID, timestamp, verb, primary account, other account, amount, fee, primary before and after, other before and after, period, original ID, description |
| POST | Ledger account, debit, credit. Belongs to preceding TX |
| CHECK | Unsigned decimal FNV-1a 64 checksum of all preceding bytes including the last LF |

Opening policy, fee and interest rules are fixed by schema version. Keep a version 1 reader when changing those rules. Never replay old events under new rates. Posted fees and interest are stored explicitly. The checksum detects accidental damage. It provides no authentication.

The reader verifies the checksum, replays commands into a fresh service, reconciles the resulting journal and requires byte-for-byte equality with the canonical reserialization. This checks all materialized records, including IDs, periods, amounts and postings. The cost includes holding the full snapshot and replayed ledger in memory.

~~~mermaid
flowchart TD
 A[Acquire session.lock directory] --> B{Current snapshot valid?}
 B -->|Yes| C[Preview in independent state]
 B -->|No| D[Confirm recovery source]
 D --> E[Validate selected copy]
 E --> F[Stage snapshot in session.lock]
 C --> F
 F --> G[Close, read back, replay and reconcile]
 G --> H[Preserve old snapshot or quarantine damage]
 H --> I[Rename staged file over vault.txt]
 I --> J[Publish candidate]
 G -->|Failure| K[Keep live state and vault.txt]
~~~

A new directory without a snapshot or recovery copies starts empty. The previous valid snapshot rotates to **previous.txt** before replacement. A manual backup replaces **backup.txt** with a verified copy of the committed snapshot. **failures.txt** is a best-effort diagnostic stream outside the ledger. The files use stream close and same-filesystem rename. There is no hardware flush guarantee after abrupt power loss.

## Recovery procedure

1. Close all sessions for this directory. If a lock remains after a crash, verify in Task Manager or the host process list that no VaultBank process still owns it. Never clear an active lock.
2. Copy the entire directory to a safe location. Rename a confirmed stale **session.lock** directory to an unused name. Files ending in .tmp inside it are uncommitted and must never be used as records.
3. Restart with the same --data-dir. If necessary choose recovery from **previous.txt** or **backup.txt** and explicitly confirm. Restoring replaces current history and counters with the selected timeline. Later operations are lost from that timeline. Keep old exports separate.
4. A valid current snapshot becomes previous on restore. A readable corrupt snapshot is copied to a numbered **damaged-N.txt** file. A damaged recovery source is rejected. For unreadable files first resolve file permissions or recover from an independent trusted copy.
5. Run ledger verification and compare account statements against expected balances. If neither copy validates, retain the damaged directory for investigation and use a separate new directory. Never edit balances manually.
