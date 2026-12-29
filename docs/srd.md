# Software Requirements Document (SRD)

## 1. Thông tin tài liệu

| Mục | Nội dung |
|---|---|
| Tên dự án | Component Map Editor |
| Loại sản phẩm | Thư viện Qt C++/QML có khả năng tích hợp |
| Phiên bản phạm vi | MVP và kiến trúc mở rộng |
| Trạng thái | Draft |
| Ngôn ngữ tài liệu | Tiếng Việt |

## 2. Tổng quan

Component Map Editor là một bộ thư viện Qt C++/QML dùng để xây dựng, chỉnh sửa, cấu hình và theo dõi các đồ thị gồm nhiều Component. Thư viện được thiết kế để nhúng vào các ứng dụng Qt lớn hơn, không phụ thuộc vào một ứng dụng độc lập cụ thể.

Bộ thư viện được tách thành hai thành phần:

- **Core runtime:** thư viện xử lý Graph, quản lý lifecycle thực thi, validation ở tầng runtime và cung cấp gRPC service hợp nhất `RuntimeService` để giao tiếp với Editor. Core cung cấp cơ chế tổng quát để ứng dụng đăng ký process/component definition, factory hoặc handler theo contract công khai và điều phối việc thực thi chúng; Core không chứa process, workflow hay business logic cụ thể của bất kỳ domain nào. Contract gRPC và message sử dụng Protocol Buffers (protobuf).
- **Editor:** thư viện chứa các module QML chính để tích hợp giao diện chỉnh sửa Graph. Editor chỉ chịu trách nhiệm chỉnh sửa, validate Graph và cung cấp cơ chế tổng quát để ứng dụng đăng ký metadata, schema, provider và process definition phục vụ authoring; Editor không chứa process, workflow hay business logic cụ thể. Phần thực thi có thể chạy trên một tiến trình nền khác. Editor sử dụng `RuntimeService` để gửi command và nhận event trạng thái qua server streaming, đồng thời có thể kết nối lại để theo dõi runtime.

Dự án có thể kèm theo các example như `customize_example` để chứng minh cách ứng dụng Qt tích hợp và tùy biến các QML module của thư viện. Example và fixture chỉ thuộc lớp ứng dụng minh họa, không được trở thành implementation hoặc dependency của Core hay Editor.

Thư viện cung cấp:

- GraphCanvas dạng lưới tọa độ để hiển thị và thao tác với Graph.
- Component và Connection để xây dựng topology xử lý.
- PropertyPanel để xem và chỉnh sửa cấu hình Component.
- Palette để tra cứu, chọn và thêm Component bằng click hoặc kéo thả.
- ExecutionPanel để điều khiển quá trình chạy/dừng Graph và quan sát trạng thái.
- Cơ chế liên kết dữ liệu đầu ra của Component nguồn với thuộc tính của Component đích.
- Cơ chế discovery và cập nhật danh mục Component tại runtime khi chương trình đang chạy.
- Khả năng đóng gói/xuất một Graph đã thiết kế thành Component để đăng ký vào catalog và sử dụng như một Component trong Graph khác.
- API C++ và QML ổn định để ứng dụng tích hợp có thể mở rộng giao diện, đăng ký Component/process và cung cấp hành vi thực thi; Core/Editor chỉ cung cấp contract, registry và cơ chế điều phối tổng quát, không cài đặt business process cụ thể.

## 3. Mục tiêu sản phẩm

1. Cho phép người dùng tạo Graph trực quan bằng cách thêm Component và nối các Component.
2. Cho phép cấu hình Component bằng biểu mẫu được sinh từ schema.
3. Cho phép truyền dữ liệu giữa các Component qua Connection trong quá trình thực thi.
4. Hỗ trợ chọn một key đầu ra của Component nguồn để cấu hình cho thuộc tính của Component đích.
5. Cho phép ứng dụng tích hợp cập nhật danh mục và metadata Component mà không cần khởi động lại.
6. Tách biệt core runtime, editor, mô hình Graph, giao diện QML và runtime execution để dễ kiểm thử, mở rộng và tái sử dụng.
7. Cho phép core runtime thực thi độc lập với Editor, kể cả trên một tiến trình nền khác, và cung cấp giao tiếp hai chiều để Editor kết nối, điều khiển và theo dõi runtime bất kỳ lúc nào.
8. Cung cấp trạng thái và lỗi đủ rõ để người dùng biết Graph đang dừng, khởi động, chạy, dừng hoặc lỗi.

## 4. Phạm vi

### 4.1. Trong phạm vi

- Mô hình Graph, Component, Connection và cấu hình Component.
- Hiển thị lưới, pan, zoom in/out, chọn, di chuyển và tạo/xóa Connection.
- Palette và cơ chế nạp danh mục Component.
- PropertyPanel dựa trên schema và dữ liệu đầu ra của Graph.
- ExecutionPanel và lifecycle điều khiển Graph.
- Discovery Component tại runtime, cập nhật danh mục và thông báo thay đổi.
- Kiểm tra tính hợp lệ của Graph trước khi chạy.
- Lưu/đọc mô hình Graph qua API của thư viện.
- Xuất/đóng gói Graph thành Component tái sử dụng được, có metadata/schema và giao diện input/output phù hợp để đăng ký vào catalog và thêm vào Graph khác.
- Core runtime xử lý Graph và giao tiếp với Editor qua gRPC service hợp nhất `RuntimeService`, với contract được định nghĩa bằng protobuf.
- Bộ protobuf schema và mã nguồn được sinh phải định nghĩa hợp đồng giao tiếp cho Graph, command, trạng thái, diagnostic, catalog, snapshot và dữ liệu quan sát.
- Các RPC điều khiển và truy vấn dùng request/response; Core runtime cung cấp server-streaming event để Editor theo dõi cập nhật gần realtime.
- Editor cung cấp các module QML chính cho chỉnh sửa, validate và theo dõi runtime.
- Khả năng thực thi runtime trên tiến trình nền khác và kết nối lại để theo dõi.
- API C++/QML cho ứng dụng Qt tích hợp.
- Example `customize_example` minh họa cách sử dụng và tùy biến QML module; mọi process/workflow cụ thể trong example phải được đăng ký từ lớp ứng dụng thông qua API công khai, không được đưa vào Core hoặc Editor.

### 4.2. Ngoài phạm vi ban đầu

- Một IDE hoàn chỉnh độc lập với hệ thống dự án riêng.
- Cài đặt process, workflow hoặc business logic cụ thể của một domain trong Core runtime hoặc Editor; các nội dung này chỉ thuộc ứng dụng tích hợp/example.
- Bắt buộc Editor phải nằm cùng tiến trình với core runtime.
- Hệ thống tài khoản, phân quyền người dùng và máy chủ quản lý Component.
- Đồng bộ chỉnh sửa Graph nhiều người dùng theo thời gian thực.
- Triển khai runtime phân tán bắt buộc qua mạng.

## 5. Người dùng và hệ thống liên quan

- **Người dùng cuối:** xây dựng Graph, cấu hình Component, chạy/dừng và theo dõi Graph.
- **Nhà phát triển ứng dụng tích hợp:** nhúng module QML/C++ vào ứng dụng Qt lớn hơn, đăng ký Component và kết nối runtime.
- **Nhà phát triển Component:** cung cấp metadata, schema thuộc tính, cổng vào/ra và handler thực thi.
- **Ứng dụng chủ:** cấp lifecycle, cấu hình môi trường và chính sách tải Component cho thư viện.
- **Runtime:** cung cấp catalog Component, thực thi Component, trạng thái và dữ liệu đầu ra thông qua `RuntimeService` và các message protobuf.

## 6. Kiến trúc mức cao

```text
Ứng dụng Qt chủ
       │
       ├── QML API
       │    ├── GraphCanvas
       │    ├── Palette
       │    ├── PropertyPanel
       │    └── ExecutionPanel
       │
       ├── Editor library
       │    ├── QML modules chỉnh sửa Graph
       │    ├── Validation client
       │    └── Runtime monitoring client
       │             │
       │             └── gRPC RuntimeService (protobuf, server-streaming event)
       │
       └── Core runtime library
            ├── Graph model/controller
            ├── Component catalog/discovery
            ├── Schema và validation
            ├── Persistence
            ├── Runtime execution service
            └── Runtime communication API
                         │
                         └── Component handlers / execution process
```

Các lớp giao diện không được tự ý thay đổi dữ liệu miền ngoài mutation API được công bố. Catalog và schema là nguồn dữ liệu dùng chung cho Palette, PropertyPanel, validation và runtime.

## 7. Nguyên tắc thiết kế

- **Tích hợp được:** thư viện phải có API rõ ràng và không yêu cầu ứng dụng chủ phụ thuộc vào implementation nội bộ.
- **Runtime-driven:** metadata và danh sách Component có thể được tải/cập nhật trong lúc ứng dụng đang chạy.
- **Schema-driven:** PropertyPanel không hard-code từng loại Component; form được dựng từ schema.
- **Deterministic:** cùng Graph, cùng catalog và cùng cấu hình phải cho kết quả validation nhất quán.
- **An toàn khi cập nhật:** catalog mới chỉ được công bố sau khi kiểm tra hợp lệ; catalog đang hoạt động không bị mất khi bản cập nhật lỗi.
- **Có thể quan sát:** trạng thái, lỗi, cảnh báo và lý do từ chối phải có thể truy vấn từ C++ và hiển thị trong QML.
- **Mở rộng độc lập:** bổ sung Component/process không yêu cầu sửa GraphCanvas, Palette, PropertyPanel, Core executor hoặc Editor; process cụ thể được đăng ký bằng contract tổng quát.
- **Ranh giới thư viện–ứng dụng:** Core và Editor không chứa implementation domain-specific. Ứng dụng tích hợp đăng ký process definition, metadata, schema, factory/handler và provider qua API công khai; thư viện chỉ lưu registry, validate contract, tạo instance và điều phối thực thi.
- **Hợp đồng protobuf:** mọi giao tiếp giữa Editor, Core runtime và các tiến trình liên quan phải dùng protobuf schema versioned, tương thích ngược trong phạm vi phiên bản được hỗ trợ và có cơ chế xử lý message không nhận diện.
- **gRPC thống nhất:** giao tiếp dùng một service hợp nhất `RuntimeService`; RPC điều khiển/truy vấn dùng request/response, còn cập nhật runtime dùng server-streaming event.
- **Kết nối lại:** sau khi mất kết nối, Editor lấy snapshot đầy đủ của runtime rồi tiếp tục nhận các event mới; không yêu cầu replay lịch sử event.
- **Phạm vi transport:** phiên bản đầu dùng gRPC qua Local TCP trên loopback để hỗ trợ Core runtime khác tiến trình.
- **Bảo vệ endpoint:** phiên bản đầu không yêu cầu xác thực; Core runtime chỉ lắng nghe trên loopback.

## 8. Tiêu chí chấp nhận cấp sản phẩm

1. Ứng dụng Qt tích hợp có thể tạo Graph, thêm tối thiểu một Component, tạo Connection và lưu Graph.
2. Người dùng có thể pan và zoom GraphCanvas mà không làm thay đổi tọa độ logic của Component.
3. PropertyPanel hiển thị đúng schema của Component được chọn và lưu được giá trị hợp lệ.
4. Khi Component nguồn có output key, PropertyPanel của Component đích có thể hiển thị key đó trong danh sách lựa chọn nếu Connection phù hợp.
5. Graph không hợp lệ không thể bắt đầu chạy và hiển thị được ít nhất một diagnostic có nguyên nhân.
6. ExecutionPanel phản ánh đúng các trạng thái dừng, khởi động, chạy, đang dừng và lỗi.
7. Component được thêm vào catalog khi chương trình đang chạy xuất hiện trong Palette mà không cần khởi động lại ứng dụng.
8. Khi cập nhật catalog thất bại, catalog hợp lệ trước đó vẫn được sử dụng.
9. Dự án build được example `customize_example`; example này sử dụng được các QML module của Editor và minh họa ít nhất một điểm tùy biến.
10. Core runtime có thể chạy độc lập với Editor, kể cả trên tiến trình khác; Editor có thể kết nối, gửi lệnh và nhận trạng thái/diagnostic khi runtime đang chạy hoặc sau khi kết nối lại.
11. Editor và Core runtime giao tiếp qua gRPC `RuntimeService` trên Local TCP loopback; các thành phần trao đổi Graph, command, trạng thái, diagnostic, catalog và dữ liệu quan sát thông qua protobuf schema đã công bố.
12. Editor nhận được event runtime qua server streaming và sau khi reconnect có thể lấy snapshot đầy đủ rồi tiếp tục nhận event mới.
13. Core runtime chỉ bind loopback và không yêu cầu xác thực trong phiên bản đầu.
14. Người dùng có thể xuất một Graph đã thiết kế thành Component, đăng ký Component đó vào catalog, rồi thêm và sử dụng nó trong Graph khác như Component thông thường; cấu hình đầu vào/đầu ra được ánh xạ rõ ràng và Graph gốc không bị thay đổi.
15. Core và Editor không chứa process/workflow/business logic cụ thể của example hoặc domain. Ứng dụng tích hợp có thể đăng ký process definition, metadata, schema và implementation handler/factory qua API tổng quát; Core có thể tạo và thực thi process đã đăng ký theo Graph/runtime contract.

## 9. Ràng buộc kỹ thuật

- Qt 6 và QML là nền tảng giao diện chính.
- C++ là nền tảng của model, service, registry và runtime adapter. Core cung cấp API đăng ký và thực thi process/component tổng quát; implementation process cụ thể do ứng dụng tích hợp cung cấp.
- Protocol Buffers là định dạng bắt buộc để tuần tự hóa và truyền thông giữa Editor, Core runtime và các tiến trình liên quan; protobuf schema phải được quản lý version và mã nguồn C++ tương ứng được sinh trong quá trình build.
- gRPC là transport/RPC bắt buộc giữa Editor và Core runtime; phiên bản đầu sử dụng Local TCP trên loopback.
- Contract phải cung cấp một `RuntimeService` hợp nhất, gồm RPC request/response cho command và truy vấn, RPC lấy snapshot, cùng server-streaming RPC cho event runtime.
- Thư viện phải có thể build và được sử dụng như một module trong ứng dụng Qt khác.
- API công khai cần có tài liệu và kiểm thử tự động tương ứng.
- Thiết kế không được buộc ứng dụng tích hợp phải sử dụng Qt Widgets.

## 10. Rủi ro và câu hỏi cần chốt

Phần này liệt kê các quyết định kiến trúc chưa được chốt. Mỗi mục nêu rõ phạm vi cần quyết định, rủi ro nếu không có quy định và hướng giải pháp cần đánh giá.

### 10.1. Giao thức discovery Component

- **Nội dung cần quyết định:** xác định cách Core runtime tìm và nạp catalog/metadata của Component.
- **Các phương án:**
  - **File local:** đọc catalog từ một hoặc nhiều file được cấu hình. Dễ triển khai và kiểm thử, phù hợp MVP nhưng cần quy định format, vị trí file và cơ chế reload.
  - **Qt plugin:** Component được đóng gói thành plugin Qt. Tích hợp tự nhiên với C++ nhưng phải quản lý ABI, dependency và vòng đời plugin.
  - **Service nội bộ:** một service cung cấp catalog qua API. Phù hợp khi catalog cần cập nhật động nhưng làm tăng thành phần vận hành.
  - **Nguồn mạng:** lấy catalog từ endpoint bên ngoài. Linh hoạt nhưng cần xử lý network failure, bảo mật, cache và version compatibility.
- **Rủi ro:** catalog không nhất quán giữa Editor và Core runtime, Component không được tìm thấy hoặc cập nhật làm hỏng Graph đang mở.
- **Câu hỏi cần chốt:** MVP dùng một nguồn local hay cho phép nhiều nguồn; ai là nguồn sự thật của catalog; cập nhật có cần atomic và rollback hay không.

### 10.2. Định dạng schema và versioning của Component

- **Nội dung cần quyết định:** xác định format metadata, input/output port, property schema, default value, constraint và phiên bản của Component.
- **Yêu cầu tối thiểu:** schema phải mô tả được dữ liệu để Palette, PropertyPanel, validation và runtime dùng chung; mỗi Component cần có định danh ổn định và version rõ ràng.
- **Rủi ro:** Editor hiển thị sai form, Graph cũ không mở được hoặc Core runtime không hiểu cấu hình do schema thay đổi.
- **Câu hỏi cần chốt:** dùng protobuf, JSON hay kết hợp; version theo Component hay theo schema chung; chính sách tương thích khi nâng cấp hoặc loại bỏ field.

### 10.3. Mô hình thread khi tải catalog và thực thi Component

- **Nội dung cần quyết định:** xác định thread/process nào thực hiện discovery, validation, xử lý command, callback và handler của Component.
- **Định hướng:** không thực hiện thao tác I/O, tải plugin, xử lý catalog hoặc Component handler nặng trên UI thread. Các thao tác runtime phải không làm treo Editor; gRPC callback cần chuyển dữ liệu về thread phù hợp trước khi cập nhật QML.
- **Rủi ro:** deadlock, race condition, truy cập QObject sai thread, UI bị treo hoặc handler này ảnh hưởng handler khác.
- **Câu hỏi cần chốt:** dùng QThread/worker pool hay tách process; mỗi Component có thread riêng hay dùng pool; quy tắc hủy, timeout và cô lập lỗi.

### 10.4. Component bị gỡ khỏi catalog khi đang được dùng

- **Nội dung cần quyết định:** xác định hành vi khi một Component đang tồn tại trong Graph nhưng không còn trong catalog hiện tại.
- **Định hướng an toàn:** không xóa tự động Component khỏi Graph. Đánh dấu Component là `missing`/`unavailable`, tạo diagnostic và chặn validation hoặc execution cho đến khi Component được khôi phục hoặc người dùng thay thế.
- **Rủi ro:** mất cấu hình người dùng, Graph đang chạy dùng implementation không xác định hoặc Editor và Core runtime có trạng thái khác nhau.
- **Câu hỏi cần chốt:** có cho phép mở/lưu Graph thiếu Component hay không; có giữ metadata/schema cuối cùng để hiển thị hay không; runtime đang chạy có được tiếp tục hay phải dừng.

### 10.5. Hợp đồng payload và output key trùng tên

- **Nội dung cần quyết định:** xác định kiểu dữ liệu, encoding, nullability, kích thước, ownership và quy tắc truyền payload qua Connection; đồng thời xác định phạm vi định danh của output key.
- **Định hướng:** output key phải duy nhất trong phạm vi một Component và Connection phải tham chiếu bằng định danh ổn định, không chỉ dựa vào label hiển thị. Payload cần có type/schema rõ ràng và được validation trước khi chạy.
- **Rủi ro:** dữ liệu bị ghi đè hoặc nối nhầm cổng, lỗi runtime do sai kiểu, payload quá lớn làm nghẽn stream hoặc không tương thích giữa phiên bản Component.
- **Câu hỏi cần chốt:** trùng key là lỗi hay cho phép namespace; có hỗ trợ conversion type hay không; giới hạn payload và chính sách xử lý message không hợp lệ là gì.
