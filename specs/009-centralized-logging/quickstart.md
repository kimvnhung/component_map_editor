# Centralized Logging Quickstart

This guide validates the feature at unit, contract, QML, and end-to-end levels. It assumes the repository is configured with Qt 6, protobuf, gRPC, SQLite, and the project's normal CMake toolchain.

## 1. Configure and build tests

From the repository root:

```bash
cmake -S . -B build/logging -DCME_BUILD_TESTS=ON -DCME_BUILD_EXAMPLES=ON
cmake --build build/logging --parallel
```

## 2. Run focused tests

Run the complete test suite:

```bash
ctest --test-dir build/logging --output-on-failure
```

The implementation should add focused coverage for:

- structured `base_log` capture, level normalization, thread-safe bounded retention, and subscriber delivery;
- protobuf compatibility and runtime stream behavior;
- RuntimeClient subscription and reconnect cutoff (no historical Core backfill);
- QML `LogPanel` construction, filter combinations, empty state, newest-first ordering, and 10,000-record retention;
- QML cutover verifying `ExecutionPanel` has no centralized log list while unrelated execution sections remain;
- Core + Editor integration showing both sources in one session store.

## 3. Manual end-to-end scenario

1. Start the example/runtime using the repository's normal example launch configuration.
2. Open the application inspector and confirm the tabs are `Properties`, `Execution`, and `Log`.
3. Trigger an Editor-side warning or information message, then generate a Core runtime event that produces a log.
4. Open `Log`; confirm both records are visible with timestamp, level, source, message, and context/code where available.
5. Select one level; confirm only that level remains.
6. Select multiple levels; confirm records from any selected level remain.
7. Enter a case-insensitive keyword matching the message, source, or displayed context; confirm matching records only.
8. Combine level and keyword filters; confirm both predicates apply.
9. Enter a non-matching keyword; confirm the explicit no-results state and clear the keyword.
10. Switch to `Execution` and back to `Log`; confirm filter state is preserved and the Execution panel still has runtime controls/status but no duplicate log list.
11. Disconnect Core and generate an Editor log; confirm it remains visible. Reconnect Core and generate a new Core log; confirm the new record appears but pre-reconnection Core history is not backfilled.
12. Generate more than 10,000 records; confirm the oldest records are silently dropped, collection continues, and the newest records remain usable.

## 4. Contract references

- Structured data and lifecycle: [data-model.md](data-model.md)
- Runtime and QML boundary: [contracts/runtime-log-stream.md](contracts/runtime-log-stream.md)
- User-facing acceptance requirements: [spec.md](spec.md)
