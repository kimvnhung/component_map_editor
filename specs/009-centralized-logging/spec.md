# Feature Specification: Centralized Logging and Log Panel

**Feature Branch**: `009-centralized-logging`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "Tập trung log cho toàn hệ thống , bao gồm log trong core và editor. Tạo riêng tab Log , gồm hiển thị log theo level, filter log theo level, keyword. Chuyển phần hiển thị log từ Execution Panel sang LogPanel."

## Clarifications

### Session 2026-12-29

- Q: Khi người dùng nhập keyword, hệ thống nên tìm trong những phần nào của mỗi bản ghi log? → A: Tìm trong message, source và context hiển thị.
- Q: Trong một phiên làm việc, LogPanel nên giữ tối đa bao nhiêu bản ghi log trước khi tự loại bỏ các bản ghi cũ? → A: Tối đa 10.000 bản ghi, loại bỏ bản ghi cũ nhất.
- Q: Khi vượt giới hạn 10.000 bản ghi, người dùng có cần nhận thông báo rằng các log cũ đã bị loại bỏ không? → A: Không thông báo, tự động loại bỏ trong nền.
- Q: Khi người dùng mở LogPanel, nên hiển thị log theo thứ tự nào? → A: Hiển thị log mới nhất ở đầu danh sách.
- Q: Khi Editor kết nối hoặc kết nối lại với Core, LogPanel có cần nhận các log đã phát sinh trước thời điểm kết nối không? → A: Chỉ nhận log phát sinh sau khi kết nối thành công.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Xem log tập trung (Priority: P1)

Là người dùng Editor, họ muốn mở một tab Log riêng để xem các thông báo phát sinh từ cả Core runtime và Editor, nhằm theo dõi trạng thái và chẩn đoán vấn đề mà không phải chuyển qua nhiều khu vực giao diện.

**Why this priority**: Đây là giá trị cốt lõi của tính năng: tạo một nơi duy nhất để quan sát hoạt động của toàn hệ thống.

**Independent Test**: Có thể khởi động Editor và Core, tạo log ở cả hai phía, mở tab Log và xác nhận các bản ghi xuất hiện cùng trong một danh sách có nguồn và nội dung phù hợp.

**Acceptance Scenarios**:

1. **Given** Core hoặc Editor phát sinh một bản ghi log, **When** người dùng mở tab Log, **Then** bản ghi đó được hiển thị với thời điểm, level, nguồn phát sinh và nội dung.
2. **Given** nhiều bản ghi phát sinh theo thời gian, **When** người dùng xem tab Log, **Then** các bản ghi được sắp xếp theo thứ tự thời gian nhất quán với bản ghi mới nhất ở đầu và bản ghi mới tiếp tục xuất hiện mà không cần thao tác tải lại thủ công.
3. **Given** Core không kết nối hoặc không phát sinh log, **When** người dùng mở tab Log, **Then** các log của Editor vẫn hiển thị và trạng thái thiếu log từ Core không làm tab bị lỗi.

---

### User Story 2 - Lọc log theo level và từ khóa (Priority: P1)

Là người dùng đang chẩn đoán vấn đề, họ muốn lọc danh sách log theo một hoặc nhiều level và tìm theo từ khóa để nhanh chóng tập trung vào các bản ghi liên quan.

**Why this priority**: Danh sách log lớn sẽ khó sử dụng nếu không thể thu hẹp kết quả theo mức độ và nội dung.

**Independent Test**: Tạo các bản ghi thuộc nhiều level và có nội dung khác nhau, chọn level và nhập từ khóa, sau đó kiểm tra rằng chỉ các bản ghi thỏa đồng thời điều kiện lọc được hiển thị.

**Acceptance Scenarios**:

1. **Given** danh sách có các bản ghi thuộc nhiều level, **When** người dùng chọn một level, **Then** chỉ các bản ghi thuộc level đó được hiển thị.
2. **Given** danh sách có các bản ghi thuộc nhiều level, **When** người dùng chọn nhiều level, **Then** các bản ghi thuộc bất kỳ level đã chọn nào được hiển thị.
3. **Given** danh sách log, **When** người dùng nhập một từ khóa, **Then** chỉ các bản ghi chứa từ khóa trong message, source hoặc context hiển thị được hiển thị.
4. **Given** người dùng đã chọn level và nhập từ khóa, **When** họ thay đổi một trong hai điều kiện, **Then** kết quả cập nhật theo cả hai điều kiện mà không xóa điều kiện còn lại.
5. **Given** không có bản ghi thỏa điều kiện, **When** người dùng xem kết quả, **Then** giao diện hiển thị trạng thái không có kết quả rõ ràng thay vì danh sách trống không có ngữ cảnh.

---

### User Story 3 - Tách hiển thị log khỏi Execution Panel (Priority: P2)

Là người dùng theo dõi một lần thực thi, họ muốn Execution Panel tập trung vào thông tin điều khiển và trạng thái thực thi, còn toàn bộ nội dung log được xem trong LogPanel riêng.

**Why this priority**: Việc phân tách giúp mỗi khu vực có mục đích rõ ràng và tránh trùng lặp nội dung.

**Independent Test**: Mở Execution Panel và LogPanel trong cùng một phiên, phát sinh log, xác nhận log xuất hiện trong LogPanel và Execution Panel không còn hiển thị danh sách log như một nội dung chính.

**Acceptance Scenarios**:

1. **Given** Execution Panel đang mở và hệ thống phát sinh log, **When** người dùng chuyển sang LogPanel, **Then** họ thấy các log tương ứng trong tab Log.
2. **Given** người dùng mở Execution Panel, **When** họ xem nội dung panel, **Then** panel hiển thị thông tin thực thi cần thiết nhưng không hiển thị khu vực danh sách log trùng lặp.
3. **Given** người dùng chuyển đổi giữa các tab, **When** họ quay lại LogPanel, **Then** các điều kiện lọc hiện tại vẫn được giữ trong phiên làm việc.

### Edge Cases

- Khi nội dung log trống hoặc chỉ chứa khoảng trắng, bản ghi vẫn phải có level và nguồn; giao diện không được lỗi khi hiển thị.
- Khi có log với level không được nhận diện, hệ thống phải giữ bản ghi và hiển thị một nhãn fallback thay vì loại bỏ hoặc làm hỏng toàn bộ danh sách.
- Khi từ khóa không khớp, giao diện phải hiển thị trạng thái không có kết quả và cho phép xóa điều kiện lọc.
- Khi Core mất kết nối trong lúc đang nhận log, các log đã nhận vẫn phải xem được và Editor tiếp tục nhận log nội bộ; khi kết nối lại, chỉ các log Core phát sinh sau khi kết nối thành công được tiếp nhận.
- Khi số lượng log lớn, giao diện phải tiếp tục phản hồi và không làm gián đoạn thao tác lọc hoặc chuyển tab.
- Khi hai bản ghi có cùng thời điểm, hệ thống phải áp dụng thứ tự ổn định để người dùng không thấy các bản ghi nhảy thứ tự tùy ý.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: System MUST collect log records generated by both Core runtime and Editor into one user-visible log stream.
- **FR-002**: Each log record MUST expose at least its timestamp, level, source, and message content.
- **FR-003**: The Editor MUST provide a dedicated Log tab containing the centralized log stream.
- **FR-004**: The Log tab MUST display log records in stable reverse chronological order, with the newest record at the top and newer records visibly distinguishable from older records.
- **FR-005**: Users MUST be able to filter log records by level, including selecting one or more levels.
- **FR-006**: Users MUST be able to filter log records by a keyword without regard to letter case; matching MUST search the message, source, and displayed context fields.
- **FR-007**: When both level and keyword filters are set, the displayed records MUST satisfy both filters.
- **FR-008**: The Log tab MUST provide a clear empty-state message when no records match the active filters.
- **FR-009**: The Log tab MUST preserve the active level and keyword filters while the user switches between tabs during the current Editor session.
- **FR-010**: Logs already received before a temporary Core connection loss MUST remain available in the Log tab, Editor-generated logs MUST remain visible while Core is unavailable, and the system MUST NOT backfill Core logs generated before a new connection or reconnection.
- **FR-011**: The Execution Panel MUST no longer present the centralized log list as its log display area; users MUST access centralized logs through the dedicated Log tab.
- **FR-012**: Moving log presentation to the Log tab MUST NOT remove the execution status and controls that are unrelated to log browsing from the Execution Panel.
- **FR-013**: The system MUST retain records with unknown levels by presenting a safe fallback level label.
- **FR-014**: The Log tab MUST remain usable with up to 10,000 retained records, including opening the tab and changing filters without an application error.
- **FR-016**: The system MUST retain at most 10,000 log records per Editor session and MUST discard the oldest records first when the limit is exceeded without interrupting log collection or displaying a user-facing notification.
- **FR-015**: Core and Editor log records MUST use the same user-visible level categories and display conventions so that users can compare records from both sources.

### Key Entities

- **Log Record**: A single observable event containing timestamp, level, source (Core or Editor), message, and an optional context suitable for display or filtering. Keyword matching covers message, source, and displayed context.

- **Log Level**: The severity category assigned to a log record, such as trace, debug, info, warning, error, or critical.
- **Log Filter**: The current set of selected levels and optional keyword used to determine which records are displayed.
- **Log Panel**: The dedicated Editor tab that presents the centralized stream and its filtering controls.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a test session, 100% of log records intentionally generated by Core and Editor are visible in the centralized Log tab with the correct source and level.
- **SC-002**: Users can find a known log record using a level and keyword filter in under 10 seconds on a stream of 10,000 records.
- **SC-003**: Applying or clearing a level or keyword filter updates the visible results within 1 second for a stream of 10,000 records in normal supported usage.
- **SC-004**: 100% of acceptance tests confirm that the Execution Panel no longer duplicates the centralized log list while its unrelated execution information remains available.
- **SC-005**: At least 90% of representative users can identify the source, level, and message of a target record on their first attempt using the Log tab.
- **SC-006**: During a temporary Core connection loss, 100% of Editor-generated records remain visible, all records received before the loss remain available for the current session, and no pre-reconnection Core records are backfilled.

## Assumptions

- Core and Editor already have a mechanism for emitting or transporting diagnostic/log events that can be extended to expose the required common record fields.
- The initial version stores logs for the current Editor session; durable log storage across application restarts is out of scope unless separately requested.
- The initial version uses the existing application language and does not require localization-specific search behavior beyond case-insensitive matching.
- The standard level categories are trace, debug, info, warning, error, and critical; unrecognized values use a fallback label.
- Log retention, export, deletion, pagination controls, and advanced query syntax are out of scope for this feature.
- Execution status and controls remain in Execution Panel; only centralized log presentation moves to LogPanel.
- The feature is library-generic and must not introduce domain-specific process or workflow behavior into Core or Editor.
- The feature may require compatible changes to the runtime event contract and Editor-facing public APIs; such changes must document compatibility impact and provide appropriate contract or integration tests.
