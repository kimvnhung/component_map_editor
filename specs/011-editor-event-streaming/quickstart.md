# Quickstart: Validate Unified Runtime Event Streaming

## Prerequisites

- Qt 6, C++ toolchain, gRPC, and Protocol Buffers dependencies are installed.
- The project is configured and built from the repository root.
- A Core runtime test server can bind to loopback.
- Focused Qt tests are built.

## Build

```bash
cmake --build build/Desktop_Qt_6_9_1_Debug -j2
```

## Focused validation

Run the streaming, runtime client, manager, and QML contract tests:

```bash
ctest --test-dir build/Desktop_Qt_6_9_1_Debug -R 'Runtime|EditorQml|CustomizeExample' --output-on-failure
```

Verified on 2026-12-30: `cmake --build build/Desktop_Qt_6_9_1_Debug -j2` succeeded and the focused streaming tests passed. `tst_RuntimeProcessPhase5` verifies initial and fresh snapshots, component statuses, accepted execution events, unsupported-version diagnostics, and stream cancellation. The documented broad filter `ctest --test-dir build/Desktop_Qt_6_9_1_Debug -R 'Runtime|EditorQml|CustomizeExample' --output-on-failure` passed all 15 tests. A literal 10-minute QtTest idle test was run with `QTEST_FUNCTION_TIMEOUT=620000 build/Desktop_Qt_6_9_1_Debug/tests/tst_EditorQmlModuleContract runtimePanelsRemainIdleForTenMinutes`. It completed successfully in 600409 ms with 3 passed, 0 failed, confirming the five runtime-aware panel sources remain free of runtime observation timers and periodic query calls during the full idle interval.

## End-to-end scenarios

1. Start Core on loopback and open the Editor with multiple runtime-aware panels.
2. Confirm one unified subscription is created for the runtime connection.
3. Publish a runtime status update, component status update, execution event, log, and rejection from Core.
4. Confirm the corresponding panels update without a periodic status/history/log/rejection query.
5. Leave the runtime idle for 10 minutes and verify zero periodic observation polling requests.
6. Interrupt the stream, change runtime state, reconnect, and verify a full snapshot is applied before new live events.
7. Send duplicate, stale, unknown, and malformed events and verify the last valid model remains intact with an actionable diagnostic.
8. Select the explicit Refresh action and verify exactly one full snapshot request updates all panels without creating another subscription.
9. Change the runtime address or close the Editor and verify the old stream is cancelled and its reader terminates.
10. Negotiate an unsupported contract version and verify the Editor exposes a clear compatibility error without falling back to polling.

## References

- Stream protocol: [contracts/unified-runtime-events.md](contracts/unified-runtime-events.md)
- Runtime entities and lifecycle: [data-model.md](data-model.md)
- Design decisions: [research.md](research.md)
