# Research: Centralized Logging and Log Panel

## Decision 1: Use a shared structured log record at the logging boundary

- **Decision**: Extend the existing `base_log` dispatch path with a structured record containing timestamp, level, source, tag/context, and message, plus an in-process subscriber/sink mechanism. Keep the existing formatted console output as a compatibility sink.
- **Rationale**: Core and Editor already use `base_log` macros, but the current dispatcher only writes to Qt/iostream and does not expose records to the Editor. A shared structured boundary captures Editor logs without scattering domain-specific logging code through UI classes and preserves existing callers.
- **Alternatives considered**:
  - Scrape Qt console output: rejected because it loses reliable fields and is fragile across platforms.
  - Add logging calls directly in every QML panel: rejected because it misses Core and service logs and couples presentation to producers.
  - Store only runtime database rows: rejected because Editor logs are not runtime persistence records.

## Decision 2: Add a versioned Core-to-Editor log event contract

- **Decision**: Add a versioned protobuf log record and a server-streaming runtime log subscription on the existing runtime event boundary. The Editor subscribes only after a successful connection/reconnection and does not request historical Core logs. The existing query API remains available for existing consumers but is not used as the live centralized stream.
- **Rationale**: The requirement is live, cross-process observation and explicitly excludes Core log backfill after reconnect. A stream expresses that lifecycle directly and follows the constitution's server-streaming runtime event requirement. The contract must carry source, level, timestamp, message, and display context/code.
- **Alternatives considered**:
  - Continue polling `ListRuntimeLogs`: rejected because it repeatedly reads historical rows, cannot reliably express the reconnect cutoff, and adds latency/duplicates.
  - Add a separate ad-hoc TCP channel: rejected because it violates the unified protobuf/gRPC boundary.
  - Backfill database history on reconnect: rejected by clarification Q5.

## Decision 3: Keep a bounded session store in the Editor

- **Decision**: Introduce a centralized Editor-side log store that accepts local structured records and subscribed Core records, deduplicates/normalizes them at ingestion, retains at most 10,000 records, and removes the oldest record first without a user notification. Expose a read model to QML.
- **Rationale**: The 10,000-record cap is a user-session requirement and must apply to the combined Core/Editor stream rather than independently to each producer. A single store also makes level filtering, case-insensitive matching, stable ordering, and reconnect behavior testable.
- **Alternatives considered**:
  - Keep separate Core and Editor models and merge in QML: rejected because retention/order/filter semantics become duplicated and inconsistent.
  - Persist the combined stream across restarts: rejected because durable cross-session log history is out of scope.
  - Use an unbounded list: rejected by the clarified memory/retention requirement.

## Decision 4: Make LogPanel the only centralized log presentation

- **Decision**: Create a reusable `LogPanel.qml` with level multi-select, case-insensitive keyword input, empty state, newest-first display, and stable tie ordering. Remove the log list from `ExecutionPanel.qml`; keep execution status and controls there. Add a `Log` tab beside `Properties` and `Execution` in the example integration.
- **Rationale**: This matches the requested UX and preserves the library boundary: the Editor module provides reusable presentation, while the integrating application chooses the tab arrangement.
- **Alternatives considered**:
  - Leave a compact log summary in ExecutionPanel: rejected because the requirement explicitly moves centralized log presentation.
  - Implement filtering in C++ only: rejected because the LogPanel needs immediate filter state and reusable QML behavior; the store remains authoritative for bounded data and normalized records.

## Decision 5: Preserve public compatibility explicitly

- **Decision**: Keep existing `runtimeLogs(limit)` and `RuntimeLogItem` query APIs for compatibility, add new versioned stream messages/RPC and new Editor log-store APIs, document the compatibility impact, and add protobuf, runtime-client, QML, and integration tests.
- **Rationale**: The constitution requires backward compatibility within supported protocol versions and documentation/testing for public C++, QML, and protobuf contracts.
- **Alternatives considered**:
  - Replace the existing query API in place: rejected because existing consumers and tests may depend on it.
  - Make the new stream editor-private: rejected because Core/Editor communication is a public library boundary and needs a contract test.

## Resolved technical context

- Language: C++17 with Qt 6/QML.
- Transport: existing protobuf/gRPC runtime boundary over loopback TCP.
- Existing persistence: SQLite runtime persistence remains for current runtime logs; the new combined session store is in-memory in the Editor.
- Existing test layers: QtTest contract/integration tests and CMake/CTest targets.
- Performance target: retain 10,000 combined records; filter updates and tab opening target under one second in the feature specification.
