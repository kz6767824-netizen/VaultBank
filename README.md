# VaultBank

[C++20](CMakeLists.txt) · [Demo](docs/DEMO_SCRIPT.md) · [Test workflow](.github/workflows/ci.yml) · [MIT](LICENSE)

A C++20 banking simulator that follows a transaction from an account rule to a balanced journal and a saved text ledger. Savings and checking accounts implement separate fee and interest policies.

![Fictional withdrawal receipt with fee and balanced journal](docs/screenshots/preview.png)

**Follow the money.** A PKR 100 withdrawal and PKR 10 fee reduce the balance from PKR 2,270 to PKR 2,160. The journal shows how the debit splits across cash and fee income.

Use fictional data only. This teaching project has no authentication, encryption or payment processing.

## Windows x64

Install Visual Studio C++ Build Tools with the Windows SDK and CMake tools including Ninja. From this directory in PowerShell run

~~~powershell
./scripts/build.ps1
./scripts/test.ps1
./scripts/demo.ps1
~~~

For persistent practice run `./scripts/run.ps1 --data-dir ./practice`. The default data directory is ./data relative to the launch directory. Use --help, --version or --no-color as needed. Type yes to confirm, /back to cancel and 0 to exit. To replay a fictional session use `Get-Content samples/demo.txt | ./build-Release/VaultBank.exe --demo`.

## Other CMake environments

Use CMake 3.20+ with a C++20 compiler and standard library. With an initialized compiler environment and Ninja, use the release or debug presets. Alternatively use the default generator.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
~~~

The executable is in build for single-configuration generators or build/Release for multi-configuration builds. PowerShell scripts use build-Release and build-Debug. Run ./scripts/test.ps1 Debug for debug checks. ./scripts/package.ps1 recreates the two ZIPs in dist and ./scripts/verify.ps1 rebuilds the extracted source and checks the packaged demo. Both preserve temporary work under dist.

## Reading order

- Start with [the four-minute demo](docs/DEMO_SCRIPT.md), [terminal guide](docs/USER_GUIDE.md) and [recovery instructions](docs/STORAGE.md).
- Review [requirements](docs/REQUIREMENTS.md), [architecture](docs/ARCHITECTURE.md), [decisions](docs/DECISIONS.md), [financial policies](docs/FINANCIAL_POLICIES.md), [journal](docs/LEDGER_DESIGN.md) and [algorithms](docs/ALGORITHMS.md).
- Evaluate [tests](docs/TEST_RESULTS.md), [audit](docs/AUDIT_REPORT.md), [finance review](docs/FINANCE_REVIEW.md), [evaluation](docs/EVALUATION.md) and [project status](docs/PROJECT_STATUS.md).
- Prepare with the [project report](docs/PROJECT_REPORT.md) and [viva questions](docs/VIVA_PREPARATION.md).

## Sample reports and test records

[Review](docs/PHASE_4_3_STATUS.md) · [Recorded demo](docs/screenshots/session.txt) · [Test results](docs/TEST_RESULTS.md)

[Statement](docs/screenshots/report-1.html), [receipt](docs/screenshots/report-2.html) and [reconciliation](docs/screenshots/report-3.html)

## Author and license

Muhammad Kashif Zulfiqar · FAST-NUCES · Progree C++ internship

Released under the [MIT License](LICENSE).
