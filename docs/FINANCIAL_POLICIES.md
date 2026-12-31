# Financial policies

VaultBank uses fictional policies for an educational PKR ledger. These figures do not describe a bank product.

## Limits and rounding

One rupee is 100 paisas. Input uses up to 64 ASCII characters, an unsigned whole number and an optional decimal point followed by one or two digits. The parser accepts zero for filters. Financial postings require a positive amount. Neither an input amount nor an account balance may exceed PKR 90,000,000,000,000.00. Negative balances are restricted to the approved checking limit.

Money stores signed 64-bit paisas. Exact addition and subtraction check bounds before evaluating. Aggregates also use checked arithmetic. Gross totals over PKR 92,233,720,368,547,758.07 can exceed the reporting range even if the individual payments fit.

For a nonnegative magnitude A and integer ratio n/d, split A into quotient q and remainder r by d. Compute q times n plus the integer quotient of (r times n + floor(d/2)) by d. Check that the final result fits before multiplying q. This avoids overflowing the intermediate product A times n. Ties round away from zero. Negative values use a separate sign so even the minimum signed value can be formatted safely.

## Product rules

| Rule | Savings | Checking |
| --- | ---: | ---: |
| Minimum opening PKR | 1,000.00 | 500.00 |
| Ordinary floor PKR | 500.00 | 0.00 |
| Optional overdraft PKR | None | 5,000.00 |
| Cash withdrawal fee PKR | 0.00 | 10.00 |
| Internal transfer fee PKR | 0.00 | 0.00 |
| Illustrative annual rate | 6.00% | 0.00% |

Only active accounts participate in payments. Checking overdraft starts disabled. Enabling it moves the floor to negative PKR 5,000.00. Repay any debt before disabling it. Cash withdrawals debit principal and fee together. A checking balance of PKR 1,000.00 therefore permits a withdrawal of PKR 990.00 without overdraft.

An active account can freeze or close. A frozen account remains readable and can return to active. Closure pays out a positive balance without a withdrawal fee, bypassing the savings floor within the same operation. A zero balance needs only a status event. Debt blocks closure. Closed accounts retain their history permanently in the current ledger. Customer deactivation requires all accounts to be closed.

## Monthly simulation

The operator selects a simulated YYYY-MM period and treats the current eligible balance as the closing snapshot. The period is a simulation label distinct from the UTC posting timestamp. The application does not reconstruct historical balances for backdated interest. Process months in sequence. Completing a later period blocks that period and all earlier periods for that account.

An active savings account receives 600 basis points annually divided by 12. Multiply the balance in paisas by 600 and divide by 120,000 with half-up rounding. For PKR 1,001.00 the exact result is 500.5 paisas, credited as PKR 5.01. Checking, frozen and closed accounts are excluded. A rounded zero still consumes the period without a financial posting. Batch failure discards the entire candidate.

## Corrections

Only an original transfer may be reversed, once, with a reason. The recipient must be able to send the amount back under current rules. The original entry remains in place and the compensating entry references it. A reversal changes neither combined customer funds nor external cash.
