# Engineering decisions

1. Integer paisas and integer basis points keep rounding reproducible on MSVC without wider compiler extensions.
2. A copy of the complete service isolates validation, cancellation and I/O errors. The cost is extra memory and linear history copying on each edit.
3. A single schema stores commands and their materialized results. Exact comparison catches inconsistent records. Schema 1 fixes the policies used for historical replay. A policy change needs a schema migration.
4. Explicit simulated month labels are separate from posting dates. A per-account latest processed month prevents repeats and earlier credits.
5. Only transfers can be reversed. New compensating postings retain the original transaction.
6. Demo state lives in memory. Explicit demo exports use demo-exports. Saved practice sessions lock one directory and use local same-volume replacement.
7. Static MSVC runtime linking simplifies classroom distribution. Narrow paths and byte-based column widths work best with ASCII names and paths.
