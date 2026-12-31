# Architecture

The executable owns one BankService and, outside demo mode, a single FileRepository. The terminal uses an injected timestamp in preview and holds the candidate until confirmation. Reports borrow the service by const reference. The core library has no terminal dependencies.

~~~mermaid
classDiagram
  class Account {
    <<abstract>>
    -Money funds
    -string state
    +balance() Money
    +calculateInterest() Money*
    +calculateFee() Money*
    +floor() Money*
  }
  Account <|-- SavingsAccount
  Account <|-- CheckingAccount
  Customer "1" --> "*" Account : owner ID
  BankService *-- Customer
  BankService *-- Account : unique_ptr
  BankService *-- TransactionLedger
  TransactionLedger *-- Transaction
  Transaction *-- Posting
  ReportGenerator --> BankService
  FileRepository --> BankService : replay
~~~

The reference diagram places deposits and withdrawals on Account. Here the service owns these operations so a balance change cannot bypass journal creation. Only this friend writes private balances. Derived classes are internal to bank.cpp. Virtual clone retains each dynamic type in a copied candidate. The customer relationship uses immutable owner IDs, with no duplicated account list.

~~~mermaid
sequenceDiagram
  participant UI
  participant BankService
  participant FileRepository
  UI->>BankService: preview command and UTC time
  BankService->>BankService: clone, apply and reconcile
  BankService-->>UI: candidate and preview
  alt user confirms persisted session
    UI->>FileRepository: save candidate
    FileRepository->>FileRepository: validate staged snapshot and replace
    FileRepository-->>UI: success
    UI->>UI: move candidate into live state and print receipt
  else cancellation or error
    UI->>UI: discard candidate
  end
~~~

~~~mermaid
stateDiagram-v2
  [*] --> ACTIVE : funded opening
  ACTIVE --> FROZEN : freeze
  FROZEN --> ACTIVE : unfreeze
  ACTIVE --> CLOSED : settle positive or zero
  CLOSED --> [*]
~~~

Closed records remain available. See STORAGE.md for the recovery diagram and LEDGER_DESIGN.md for transfer validation.

## Presentation and state

Savings and checking accounts supply the annual rate, fee and floor through virtual methods. Available cash accounts for the fee and floor. Frozen and closed accounts expose no withdrawable funds. The console previews a candidate, requests confirmation and saves before issuing a receipt. Verification checks each posting and rebuilds balances before the dashboard reports success.
