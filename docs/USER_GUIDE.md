# Terminal guide

Use fictional information only. Run the executable with --demo to work in memory. Normal sessions save each confirmed change to the selected data directory. Keep exports and backups private even for practice. Use --no-color for plain output.

Enter one menu number per line. Use uppercase identifiers including prefixes and leading zeros. Enter PKR as digits with up to two fractional places, without currency signs or grouping. Type **yes** in lowercase to confirm. Any other confirmation response cancels. Use /cancel or /back before confirmation to return to the main menu. EOF exits. Interactive report previews pause every twenty lines. Press Enter to continue.

| Key | Workflow |
|---|---|
| 1 | Inspect portfolio counts, balances, recent activity, latest posting month and reconciliation. |
| 2 | Register a customer with name, optional email and phone, then city. Search by name or ID with optional status. Use an exact ID to include owned accounts. Edit replaces all contact fields. Close accounts before deactivation. |
| 3 | Open SAVINGS or CHECKING using a customer ID. Filter by ID, type and status. Freeze or unfreeze, settle and close, or switch checking overdraft on or off. Settle debt first. |
| 4, 5 | Deposit or withdraw cash. Inspect the fee and resulting balance before committing. |
| 6 | Transfer between distinct active accounts. Enter source, destination and amount. |
| 7 | Filter journal history. Leave optional fields empty to include all. Date and amount limits are inclusive. Type amount for ascending order or press Enter for posting order. |
| 8 | Enter a savings ID or * for all eligible accounts and a simulated YYYY-MM. Review credits. The current balance stands for that month-end. Processing skips earlier or already processed months. |
| 9 | Generate a statement, customer summary, receipt, monthly activity totals or portfolio analysis. Statements show the balance before the first selected day and include fees in debits. Dates use UTC YYYY-MM-DD. |
| 10 | Compare account statistics and cash flows. Statistics include closed accounts. Gross cash totals include openings and settlements. Transfers and reversals are separate. Posting month can differ from a simulated interest period. |
| 11 | Reconcile and view account control events. |
| 12 | Confirm manual backup replacement, or restore manual or previous records. Restoring discards newer changes. In demo this resets the sample instead. |
| 13, 14 | Read help or reverse an original transfer using its transaction ID and a reason. |
| 0 | Exit. |

At an export prompt, press Enter to skip or enter txt, csv or html. The terminal prints the new file path. HTML prints offline through the browser. Multi-table CSV files contain separate titled sections. Spreadsheet-sensitive leading characters are prefixed with an apostrophe.

## Terminal and print options

Use --no-color or set NO_COLOR. Set COLUMNS to 60, 80, 100, 120 or 160 for reproducible text captures. Export HTML for an offline A4 print layout. [Statement](screenshots/report-1.html), [receipt](screenshots/report-2.html) and [reconciliation](screenshots/report-3.html)
