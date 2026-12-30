# Feature Specification: Show gRPC Errors in LogPanel

**Feature Branch**: `dev-with-speckit`

**Created**: 2026-12-30

**Status**: Draft

**Input**: User description: "Fix bug lỗi grpc không hiện trên log Panel?"

## Clarifications

### Session 2026-12-30

- Q: Khi giao tiếp gRPC giữa Editor và Core thất bại, những loại lỗi nào cần được ghi vào LogPanel? → A: Ghi mọi lỗi gRPC đã được xử lý giữa Editor và Core, gồm request/response và luồng sự kiện; không ghi trùng cùng một lỗi.
- Q: Khi cùng một lỗi gRPC được báo lại nhiều lần do retry hoặc nhiều callback, hệ thống nên xác định “cùng một lỗi” như thế nào? → A: Mỗi lần gRPC thất bại là một bản ghi riêng; chỉ loại bỏ bản ghi trùng do cùng một callback xử lý lặp.
- Q: Khi LogPanel đang đóng, lỗi gRPC mới phát sinh nên được xử lý thế nào khi người dùng mở lại panel? → A: Lưu lỗi vào stream log của phiên; hiển thị khi người dùng mở lại LogPanel.
- Q: Khi lỗi gRPC xảy ra, LogPanel nên hiển thị nguồn lỗi là “Editor”, “Core”, hay cả nguồn cụ thể của thao tác? → A: Hiển thị `Editor` hoặc `Core`, kèm ngữ cảnh gRPC và thao tác khi có.
- Q: Nếu lỗi gRPC không có thông điệp hoặc thông tin ngữ cảnh, nội dung fallback nào nên được hiển thị? → A: `gRPC request failed`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See gRPC failures in LogPanel (Priority: P1)

Là người dùng Editor, khi giao tiếp với Core runtime qua gRPC gặp lỗi, họ muốn thấy lỗi đó trong LogPanel cùng với thông tin nguồn và mức độ, để có thể biết kết nối hoặc thao tác nào thất bại và chẩn đoán vấn đề.

**Why this priority**: Nếu lỗi gRPC không xuất hiện, người dùng không có dấu hiệu phù hợp để phân biệt thao tác thất bại với thao tác đang chờ hoặc không có phản hồi.

**Independent Test**: Tạo một lỗi gRPC có thể quan sát được trong phiên Editor, mở LogPanel và xác nhận bản ghi lỗi xuất hiện với nội dung hữu ích, nguồn gRPC/Core và level lỗi.

**Acceptance Scenarios**:

1. **Given** một yêu cầu giao tiếp giữa Editor và Core phát sinh lỗi gRPC, **When** lỗi được xử lý, **Then** LogPanel hiển thị một bản ghi tương ứng với thời điểm, level lỗi, nguồn và nội dung lỗi.
2. **Given** nhiều lỗi gRPC phát sinh, **When** người dùng mở LogPanel, **Then** mỗi lỗi được hiển thị như một bản ghi riêng và không bị gộp hoặc bỏ qua.
3. **Given** LogPanel đang được lọc theo level Error, **When** lỗi gRPC phát sinh, **Then** bản ghi lỗi gRPC thỏa bộ lọc và xuất hiện trong kết quả đang hiển thị.

---

### User Story 2 - Diagnose the failed gRPC operation (Priority: P2)

Là người dùng đang chẩn đoán lỗi runtime, họ muốn bản ghi gRPC cho biết ngữ cảnh tối thiểu của lỗi, để xác định thao tác hoặc phía hệ thống liên quan mà không cần suy đoán từ một thông báo chung chung.

**Why this priority**: Nội dung lỗi có thể hiển thị nhưng vẫn không hữu ích nếu không xác định được nguồn hoặc thao tác gây lỗi.

**Independent Test**: Gây lỗi ở các thao tác gRPC khác nhau và kiểm tra bản ghi trong LogPanel có thể phân biệt nguồn/thao tác và giữ thông điệp lỗi gốc khi có sẵn.

**Acceptance Scenarios**:

1. **Given** một lỗi gRPC có mã trạng thái và thông điệp, **When** bản ghi được hiển thị, **Then** người dùng có thể nhận biết đây là lỗi gRPC và thấy mã trạng thái cùng thông điệp tương ứng khi các giá trị đó có sẵn.
2. **Given** lỗi xảy ra khi Core không kết nối hoặc kết nối bị ngắt, **When** lỗi được báo cáo, **Then** LogPanel vẫn nhận được bản ghi lỗi và Editor không bị crash.
3. **Given** lỗi gRPC có thông tin tùy chọn bị thiếu, **When** bản ghi được tạo, **Then** bản ghi vẫn hiển thị an toàn với các trường bắt buộc còn lại và không làm hỏng danh sách log.

### Edge Cases

- Một lần retry tạo ra nhiều lần gRPC thất bại; mỗi lần thất bại là một bản ghi riêng, nhưng cùng một callback xử lý lặp không được tạo bản ghi trùng.
- Lỗi gRPC xảy ra trước khi Core kết nối thành công.
- Nhiều lỗi gRPC có cùng thời điểm; thứ tự hiển thị phải ổn định.
- Thông điệp lỗi rỗng hoặc chỉ chứa khoảng trắng; bản ghi phải hiển thị nội dung fallback `gRPC request failed`.
- Mã trạng thái gRPC không được nhận diện; bản ghi không bị loại bỏ và hiển thị giá trị fallback.
- Lỗi gRPC xảy ra trong lúc LogPanel đang đóng; bản ghi vẫn được lưu trong stream log của phiên và hiển thị khi người dùng mở lại panel.
- LogPanel đang áp dụng bộ lọc không bao gồm level Error; bản ghi phải được lưu dù không hiển thị trong kết quả hiện tại.
- Core mất kết nối trong lúc đang nhận sự kiện; các log đã nhận vẫn giữ nguyên và Editor tiếp tục hoạt động an toàn.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: System MUST create exactly one user-visible log record for every distinct gRPC communication failure handled by the Editor-to-Core runtime integration, covering request/response calls and runtime event streams.
- **FR-002**: Each gRPC failure record MUST identify the failure as gRPC-related and MUST include the error level, timestamp, source (`Editor` or `Core`), and a non-empty user-readable message.
- **FR-003**: Each gRPC failure record MUST preserve the original gRPC status code and status message when those values are available.
- **FR-004**: The gRPC failure record MUST include the related operation or request context when it is available, and MUST present that context as gRPC-related information alongside the `Editor` or `Core` source so users can distinguish failures from different runtime operations.
- **FR-005**: LogPanel MUST display gRPC failure records using the same ordering, level categories, filtering, and empty-state behavior as other centralized log records.
- **FR-006**: gRPC failure records MUST be retained in the current Editor session even when the active LogPanel filter temporarily hides them.
- **FR-011**: Each distinct failed gRPC attempt MUST produce its own record, including retry attempts; repeated handling of the same failure by one callback MUST NOT create duplicate records.
- **FR-007**: A gRPC failure MUST NOT crash, close, or leave LogPanel in an unusable state, regardless of whether LogPanel is currently open.
- **FR-012**: gRPC failure records generated while LogPanel is closed MUST remain in the current session log stream and MUST be displayed when the user opens LogPanel.
- **FR-008**: Missing or unrecognized gRPC status details MUST use safe fallback values, including `gRPC request failed` when the status message and operation context are unavailable, and MUST NOT prevent the failure record from being collected or displayed.
- **FR-009**: The feature MUST preserve existing Editor and Core runtime behavior apart from making handled gRPC failures observable in the centralized log stream.
- **FR-010**: The gRPC error reporting behavior MUST remain compatible with the existing centralized logging and runtime event contracts; any contract change MUST preserve supported existing consumers.

### Key Entities *(include if feature involves data)*

- **gRPC Failure Record**: A centralized log record representing a failed Editor-to-Core communication, including timestamp, level, source, user-readable message, status details when available, and optional operation context.
- **LogPanel**: The Editor surface that displays centralized log records and applies level and keyword filters.
- **Runtime Operation**: A user- or system-initiated interaction between Editor and Core that may succeed or fail through gRPC.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of intentionally induced handled gRPC failures in request/response calls and runtime event streams produce exactly one corresponding visible record in the centralized LogPanel stream.
- **SC-002**: Users can identify that a failed operation was caused by gRPC and read its status/message details within 10 seconds of opening LogPanel.
- **SC-003**: 100% of tested gRPC failures leave the Editor and LogPanel usable, without a crash, forced close, or misleading success state.
- **SC-004**: 100% of tested gRPC failure records remain available after changing or clearing LogPanel filters during the same Editor session, including records generated while LogPanel was closed.
- **SC-005**: At least 90% of representative diagnostic scenarios allow users to determine the affected runtime operation from the displayed gRPC record without consulting an alternate log source.

## Assumptions

- The existing centralized logging stream and LogPanel are the user-visible destination for runtime and Editor logs.
- The existing gRPC integration already receives or can identify handled communication failures; this feature makes those failures observable rather than changing the underlying retry or recovery policy.
- The initial scope covers failures handled by the Editor-to-Core runtime integration and excludes unrelated transport libraries or unhandled process crashes.
- Logs remain session-scoped according to the existing centralized logging behavior; durable storage across application restarts is out of scope.
- The feature is library-generic and must not introduce domain-specific behavior into Core or Editor.
- Existing log level filtering and keyword search behavior remain unchanged except that gRPC failure records participate in them.
