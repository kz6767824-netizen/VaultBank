# VaultBank viva preparation

## C++ design

1. **What does VaultBank simulate?** It records fictional PKR transactions and checks how money moves between accounts.
2. **What is encapsulation?** An object hides its state and exposes controlled operations. Account keeps its funds private.
3. **Why is there no balance setter?** A direct assignment could bypass fees, minimum balances and the journal.
4. **Why make BankService a friend?** It can update both sides of a transfer together while callers receive read-only account information.
5. **What is inheritance?** A derived class uses a base interface and adds specialized behavior. Both account types inherit Account.
6. **Why is Account abstract?** There is no universal fee or interest policy. A concrete type supplies these rules.
7. **What is a pure virtual function?** A virtual declaration ending in = 0 requires a concrete subclass to supply the behavior.
8. **What happens at runtime?** Calling calculateFee through an Account reference selects the actual object's implementation.
9. **Why use override?** The compiler catches signature mistakes that would otherwise hide the base function.
10. **Why use a virtual destructor?** Deleting a derived object through an Account pointer must destroy the complete object.
11. **What is object slicing?** Copying a derived object into a concrete base value loses derived information. Abstract references and pointers avoid it.
12. **Who owns each account?** A unique_ptr in the service's account map owns one account and destroys it automatically.
13. **Why clone accounts?** A preview needs separate mutable objects with the same dynamic types as the originals.
14. **What is RAII?** Resource lifetime follows object lifetime. File streams close and a repository releases its lock on normal destruction.
15. **Why use const accessors?** Reports can inspect balances without changing them.

## Financial rules

16. **Why count paisas?** One paisa is the smallest supported unit. Integer addition gives exactly 30 paisas for 10 plus 20.
17. **Why avoid floating point?** Many decimal fractions have no exact finite binary representation. Rounding errors can accumulate.
18. **How is overflow prevented?** Check the input and arithmetic limits before calculating a result.
19. **What is a basis point?** It is one hundredth of one percent. An annual rate of 600 basis points equals 6%.
20. **Why divide by 120000?** A rate in basis points needs division by 10000, and a year contains 12 monthly periods.
21. **How does half-up rounding work?** A positive amount exactly halfway between two paisas rounds to the higher one. PKR 5.005 becomes PKR 5.01.
22. **How can multiplication overflow be avoided?** Split the original amount into quotient and remainder before multiplying by the rate.
23. **Which balance earns interest?** The active savings balance at the simulated month-end snapshot earns interest.
24. **How are duplicate credits stopped?** Each savings account tracks its latest processed month. Earlier and equal months are ineligible.
25. **Can checking customers withdraw their full balance?** Without overdraft they must leave enough to cover the PKR 10 fee.
26. **Why reject disabling an overdraft on a negative balance?** The debt would immediately violate the new zero floor.
27. **Why is closure special?** Settlement pays the remaining positive balance and closes the account together. An active savings balance cannot fall below its floor.

## Journal and safety

28. **What is double entry?** Each transaction has at least two lines with equal total debits and credits.
29. **Why credit a customer deposit?** The bank owes the customer more. Cash increases by a debit.
30. **How is a withdrawal fee recorded?** Debit the customer for amount plus fee, credit cash for the withdrawal and fee income for the fee.
31. **Does a transfer increase bank cash?** No. One customer's debit equals another customer's credit.
32. **What is reconciliation?** Reconstruct balances from journal postings and compare them with the stored account balances.
33. **What is atomicity?** Both transfer balances and all journal lines commit as a unit, or the old state remains.
34. **How does exception safety help?** A failed preview or save discards the candidate while the live service still owns its original data.
35. **Why keep a reversed transfer?** Its compensating entry refers to the original, showing both the mistake and correction.
36. **Why check funds again before reversal?** The recipient may already have spent some of the transferred amount.
37. **Why keep failures separate?** A rejected command has no financial effect and must never enter cash totals.

## Storage and evaluation

38. **What does fstream provide?** Standard file-based streams read and write text, including the separate failure log.
39. **Why quote fields?** A customer's name can contain spaces and quotation marks. Escaping preserves field boundaries.
40. **How can corrupted balances be detected?** Check the file checksum, replay the events and compare regenerated records with the stored records.
41. **Why stage a file?** The program can close, reopen and validate the complete replacement before touching the current snapshot.
42. **Why lock a directory?** Two sessions could each save their own snapshot and silently lose one session's updates.
43. **How expensive is account lookup?** A map needs logarithmic comparisons in the number of accounts.
44. **How expensive is a full snapshot?** Writing every record requires time proportional to the serialized byte count. Replaying commands adds validation and lookup costs.
45. **What is a useful boundary test?** Reach the exact overdraft floor including the fee, then reject a further withdrawal without changing the balance.
46. **How can a save failure be tested?** Block the staging path in an isolated directory and check both live and reloaded balances.
47. **Why test in Release too?** Optimizations and disabled debug assertions can change behavior. Explicit test checks remain active.
48. **Is the simulation suitable for real banking?** No. It lacks authenticated access, encrypted storage, regulatory controls and production disaster recovery.

## How can you verify the displayed calculations?

The original 25 customers own 50 accounts. The 281 entries reconcile. Positive balances of PKR 367,661.06 less PKR 740.00 of overdrafts give PKR 366,921.06 net. A PKR 100 withdrawal costs PKR 110 with the fee. The transfer and reversal preserve total customer funds. April interest adds PKR 50.65 once. Repeating the period fails. The February-onward statement opens at PKR 10,377.13 and closes at PKR 10,180.19 after 285 total ledger entries.

Finance tests exercise the original acceptance cases, randomized transfers and reconstruction from postings. The demo rechecks debit and credit equality before displaying the ledger status.
