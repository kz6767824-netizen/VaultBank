# Windows verification for phase 4.3

MSVC 19.52.37032 x64, C++20, Ninja and CTest. Baseline passed 4/4 suites in each configuration. Final Release, Debug and RelWithDebInfo with AddressSanitizer passed 5/5 each. The additional presentation suite exercises redirected input, cancellation, EOF, long names, empty records, demo isolation and dashboard values at 60, 80, 100, 120 and 160 columns.

Run scripts/test.ps1 with Release and Debug. To reproduce ASan in a developer shell use

```
cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo "-DCMAKE_CXX_FLAGS=/EHsc /fsanitize=address" -DCMAKE_EXE_LINKER_FLAGS=/INCREMENTAL:NO
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

## CTest output in Release, Debug and ASan order

```
1/5 Test #1: finance ..........................   Passed    0.19 sec
2/5 Test #2: storage ..........................   Passed    0.16 sec
3/5 Test #3: reports ..........................   Passed    0.50 sec
4/5 Test #4: cli ..............................   Passed    0.31 sec
5/5 Test #5: presentation .....................   Passed    0.17 sec
100% tests passed, 0 tests failed out of 5
Total Test time (real) =   2.09 sec
1/5 Test #1: finance ..........................   Passed    1.05 sec
2/5 Test #2: storage ..........................   Passed    0.11 sec
3/5 Test #3: reports ..........................   Passed    0.08 sec
4/5 Test #4: cli ..............................   Passed    0.28 sec
5/5 Test #5: presentation .....................   Passed    0.59 sec
100% tests passed, 0 tests failed out of 5
Total Test time (real) =   2.12 sec
1/5 Test #1: finance ..........................   Passed    3.83 sec
2/5 Test #2: storage ..........................   Passed    0.21 sec
3/5 Test #3: reports ..........................   Passed    0.16 sec
4/5 Test #4: cli ..............................   Passed    0.38 sec
5/5 Test #5: presentation .....................   Passed    1.11 sec
100% tests passed, 0 tests failed out of 5
Total Test time (real) =   5.71 sec
```

The original 25 customers own 50 accounts. The 281 entries reconcile. Positive balances of PKR 367,661.06 less PKR 740.00 of overdrafts give PKR 366,921.06 net. A PKR 100 withdrawal costs PKR 110 with the fee. The transfer and reversal preserve total customer funds. April interest adds PKR 50.65 once. Repeating the period fails. The February-onward statement opens at PKR 10,377.13 and closes at PKR 10,180.19 after 285 total ledger entries.

Finance tests exercise the original acceptance cases, randomized transfers and reconstruction from postings. The demo rechecks debit and credit equality before displaying the ledger status.

## Release benchmark

Single local run in milliseconds. Replay and verification exclude generation, interactive preview and file persistence. Results vary with system load.

```
1000 customers 10000 entries. Replay including verification 49 ms. Reverify 16 ms
1000 customers 25000 entries. Replay including verification 114 ms. Reverify 40 ms
```

ASan exercised the suites without a reported violation. Leak detection and UBSan were not verified on Windows.
