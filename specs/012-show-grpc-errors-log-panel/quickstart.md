# Quickstart: Validate gRPC Errors in LogPanel

## Prerequisites

- Qt 6 development tools and the project's C++ toolchain are installed.
- gRPC/Protocol Buffer dependencies are available through the existing CMake setup.
- Configure a build directory using the repository's normal CMake workflow.

## Build and run focused tests

From the repository root:

```bash
cmake --build build --target tst_RuntimeClient tst_CentralizedLoggingContract
ctest --test-dir build -R 'tst_RuntimeClient|tst_CentralizedLoggingContract' --output-on-failure
```

If the active build directory differs, substitute that existing build directory.

## Validation scenarios

### 1. Unary gRPC failure

Use the in-process gRPC fixture in `tests/tst_RuntimeClient.cpp` to make a control or query RPC return a non-OK status such as `UNAVAILABLE` with a non-empty message.

Expected:

- The call still returns `false` and exposes the existing caller error.
- One centralized error record is emitted.
- The record identifies gRPC, includes the operation context and numeric status, uses source `editor`, and preserves the original message.

### 2. Empty status message fallback

Return a non-OK status with an empty or whitespace-only status message.

Expected:

- One record is emitted with the message `gRPC request failed`.
- The record remains valid and searchable even if operation context is also absent.

### 3. Runtime event stream failure and reconnect

Make the event-stream fixture return a non-cancelled failure from `Finish()`, allow the client to perform its normal reconnect attempt, and observe the centralized records.

Expected:

- Each failed connection attempt produces one error record.
- The existing diagnostic/reconnect behavior continues.
- The same stream termination is not logged a second time by manager diagnostic handling.

### 4. Intentional cancellation

Start a runtime log/event subscription and stop it through the existing stop/shutdown path.

Expected:

- Cancellation used for intentional shutdown does not create a user-visible gRPC error record.
- The subscription thread still joins cleanly.

### 5. LogPanel/session behavior

Append or receive a gRPC-shaped error record while LogPanel is closed, then open the panel and exercise the existing Error filter and keyword search.

Expected:

- The record is present when the panel opens.
- Filtering by `error` shows it; other active filters may hide it without deleting it.
- Searching by gRPC, status code, operation, source, or original message finds it according to existing store behavior.
- Record ordering remains newest-first and same-timestamp ordering remains stable.

### 6. Retention and compatibility regression

Run the existing centralized logging contract tests and verify the 10,000-record retention limit, unknown-level fallback, filtering, and ordering continue to pass.

The complete field and compatibility contract is in [contracts/grpc-error-logging.md](contracts/grpc-error-logging.md), and the record mapping is in [data-model.md](data-model.md).
