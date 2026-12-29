# Thiết kế chi tiết hệ thống (SDD)

## 1. Mục đích và phạm vi

Tài liệu mô tả thiết kế của Component Map Editor, một thư viện Qt 6/C++/QML để xây dựng, chỉnh sửa, kiểm tra và thực thi Graph gồm nhiều Component. Thư viện gồm hai thành phần: Core runtime xử lý và thực thi Graph, cung cấp đầy đủ giao tiếp runtime; Editor cung cấp các module QML chính, chỉ chịu trách nhiệm chỉnh sửa và validate Graph, đồng thời có thể theo dõi runtime.

Core runtime có thể chạy tách khỏi Editor, kể cả trên tiến trình nền khác. Editor kết nối qua một `RuntimeService` thống nhất, dùng protobuf và gRPC. Dự án có example `customize_example` minh họa tích hợp và tùy biến các QML module. Những quyết định chưa chốt trong SRD vẫn để mở trong thiết kế này.

## 2. Mục tiêu kiến trúc

- Tách biệt mô hình miền, giao diện, tích hợp mở rộng và thực thi runtime.
- Bảo đảm mọi thay đổi đồ thị tương tác đi qua một ranh giới điều phối có thể kiểm tra và hoàn tác.
- Cho phép bổ sung loại thành phần, chính sách kết nối, lược đồ thuộc tính, quy tắc kiểm tra và ngữ nghĩa thực thi mà không gắn logic miền vào giao diện.
- Tách hoàn toàn process/workflow/business logic cụ thể khỏi Core và Editor. Thư viện chỉ định nghĩa contract, registry, lifecycle và cơ chế điều phối tổng quát; ứng dụng tích hợp đăng ký definition và implementation.
- Core cung cấp phương thức tổng quát để đăng ký process/component definition cùng factory/handler, resolve instance theo type/version và thực thi qua runtime context; không có process cụ thể được biên dịch sẵn vào thư viện.
- Editor cung cấp phương thức tổng quát để đăng ký component metadata, schema, connection policy, validation/action provider và execution semantics descriptor để authoring/validation không hard-code domain.
- Chuẩn hóa chẩn đoán kiểm tra để giao diện và tích hợp có thể phân biệt lỗi, cảnh báo và thông tin.
- Hỗ trợ runtime thực thi Graph và cung cấp trạng thái, diagnostic, catalog cùng dữ liệu quan sát cho Editor.
- Duy trì hợp đồng giao tiếp protobuf có version và tương thích ngược.

## 3. Bối cảnh và các miền chức năng

### 3.1. Miền biên tập

Người dùng xây dựng đồ thị có định danh, tiêu đề, thành phần, kết nối, vị trí và thuộc tính. Thành phần tham chiếu loại và có thể giữ danh tính/phiên bản của hợp đồng thành phần cùng ảnh chụp metadata. Kết nối có hướng, gắn nguồn, đích, nhãn và thuộc tính. Đồ thị có thể chỉ định thành phần bắt đầu.

### 3.2. Miền mở rộng

Các gói mở rộng công bố năng lực qua manifest và các provider có hợp đồng. Các năng lực bao gồm loại thành phần, chính sách kết nối, lược đồ thuộc tính, xác thực, hành động và ngữ nghĩa thực thi. Bộ đăng ký tập hợp các provider, kiểm tra tính tương thích và cung cấp truy vấn thống nhất cho các dịch vụ miền.

### 3.3. Miền triển khai và runtime

Runtime xử lý Graph và thực thi Component đã được đăng ký. Core không triển khai process cụ thể; process được mô tả bằng definition/descriptor và được cung cấp implementation qua factory/handler hoặc execution contract của ứng dụng tích hợp. Runtime chỉ chịu trách nhiệm registry, resolve, lifecycle, context, routing, validation và điều phối invoke. Chi tiết mô hình thread/process và chính sách hàng đợi chưa được chốt; thiết kế không áp đặt actor, mailbox hay chính sách hàng đợi. Trạng thái và lỗi được quản lý tách khỏi giao diện biên tập.

### 3.4. Miền trình bày

Giao diện QML hiển thị GraphCanvas dạng lưới, Component, Connection, PropertyPanel, Palette và ExecutionPanel. Canvas hỗ trợ pan, zoom, chọn, di chuyển và tạo/xóa Connection; PropertyPanel dựng biểu mẫu từ schema và có thể chọn output key của Component nguồn để liên kết với thuộc tính Component đích khi Connection phù hợp. Giao diện hiển thị diagnostic và trạng thái runtime. Giao diện gửi ý định thao tác đến lớp điều khiển, thay vì tự ý sửa trực tiếp mô hình ngoài mutation API được công bố.

## 4. Phân rã kiến trúc

```text
┌──────────────────────────────┐
│          Giao diện QML        │
│ Canvas · Palette · Inspector  │
└──────────────┬───────────────┘
               │ ý định / quan sát
┌──────────────▼───────────────┐
│     Mặt tiền và điều khiển    │
│ Facade · Controller · Undo   │
└──────┬───────────────┬───────┘
       │               │
┌──────▼─────┐   ┌─────▼──────────────┐
│ Mô hình đồ │   │ Dịch vụ miền       │
│ thị        │   │ Kiểm tra · Schema  │
└────────────┘   │ Định tuyến · Export│
                 └──────┬─────────────┘
                        │ hợp đồng triển khai / RPC
                 ┌──────▼─────────────┐
                 │ Runtime độc lập    │
                 │ Catalog · Execution│
                 │ State · Monitoring │
                 └────────────────────┘
```

### 4.1. Mặt tiền ứng dụng

Mặt tiền ứng dụng là điểm truy cập ổn định cho QML và tích hợp biên tập. Nó sở hữu hoặc điều phối các đối tượng đồ thị, registry loại, bộ lệnh hoàn tác, controller, dịch vụ kiểm tra, registry schema, registry tùy chọn động và dịch vụ xuất/nhập. API của mặt tiền tập trung vào thao tác miền tổng quát như tạo, nhân bản, xóa, cập nhật thuộc tính, nối cổng và kiểm tra đồ thị.

### 4.2. Mô hình đồ thị

Mô hình giữ tập hợp thành phần và kết nối cùng các chỉ mục theo định danh để truy vấn hiệu quả. Các đối tượng miền phát tín hiệu khi thêm, xóa hoặc thay đổi. Cập nhật theo lô gom tín hiệu nhằm tránh giao diện dựng lại nhiều lần trong quá trình nhập hoặc thay thế đồ thị. Định danh phải duy nhất trong phạm vi đồ thị; tham chiếu kết nối phải trỏ tới thành phần tồn tại.

### 4.3. Điều khiển chỉnh sửa và hoàn tác

Controller là cổng ghi mặc định cho thao tác tương tác. Trước khi áp dụng thay đổi, controller có thể kiểm tra ý định, áp chính sách miền và gọi bộ kiểm tra bất biến. Các thao tác có thể hoàn tác được biểu diễn thành lệnh; UndoStack là nguồn sự thật cho lịch sử undo/redo. Việc tách ý định khỏi lệnh thực thi cho phép đo độ trễ, từ chối thao tác không hợp lệ và giữ quy tắc chỉnh sửa nhất quán.

### 4.4. Dịch vụ miền

Các dịch vụ miền trong thư viện chỉ cung cấp cơ chế tổng quát và không chứa implementation của một domain cụ thể. Process/workflow của ứng dụng được đăng ký qua các contract tương ứng rồi được registry/lifecycle sử dụng.

- **Process registration (Core):** ứng dụng đăng ký `RuntimeExtensionPack` hoặc các component definition tương đương, gồm type ID ổn định, version, descriptor/schema, input/output contract và factory tạo handler. Registry từ chối type trùng, definition thiếu hoặc factory không hợp lệ; đăng ký thành công mới được catalog công bố.
- **Process execution (Core):** runtime resolve type/version từ Graph và catalog, tạo handler instance, cấp `RuntimeContext`/`RuntimeEmitter`, invoke theo lifecycle và trả output/diagnostic. Handler do ứng dụng cung cấp; Core không biết semantics business của handler.
- **Process registration (Editor):** ứng dụng đăng ký component type, connection policy, property schema, validation/action provider và execution-semantics descriptor qua `ExtensionContractRegistry`/`ComponentMapEditorFacade`. Editor dùng các contract này để palette, schema form và validation; không thực thi business process.
- **Example boundary:** `customize_example` đặt toàn bộ provider, definition, fixture và handler domain-specific ở lớp ứng dụng/example. Các file này không được đưa vào target/library Core hoặc Editor và không được xem là API nội bộ của thư viện.

- **Kiểm tra đồ thị:** tạo ảnh chụp dữ liệu ổn định và chuyển cho các provider. Kết quả gồm danh sách issue có mã, thông điệp, mức độ và ngữ cảnh. Kết quả tổng hợp không hợp lệ khi có lỗi; cảnh báo vẫn được giữ để UI trình bày.
- **Chính sách và loại:** registry tra cứu mô tả loại, chuẩn hóa dữ liệu kết nối và quyết định khả năng nối giữa các cổng.
- **Schema thuộc tính:** mô tả trường, nhóm, kiểu dữ liệu, ràng buộc và tùy chọn động để giao diện dựng biểu mẫu nhất quán.
- **Định tuyến:** tính tuyến kết nối, ưu tiên đường đi trực giao và cung cấp số liệu tái tính toán cho lớp kết xuất.
- **Xuất/nhập:** chuyển đổi mô hình biên tập thành biểu diễn trao đổi có cấu trúc; quá trình nhập cần xác thực dữ liệu và cập nhật theo lô.
- **Đóng gói Graph thành Component:** tạo định nghĩa Component tái sử dụng từ Graph đã thiết kế, gồm Graph nội bộ, metadata, schema cấu hình và giao diện cổng vào/ra; hỗ trợ đăng ký vào catalog để dùng trong Graph khác.
- **Triển khai:** chuyển đồ thị hợp lệ thành dữ liệu runtime phù hợp để Core runtime kiểm tra và thực thi.

### 4.5. Giao diện và kết xuất

Canvas quản lý luồng cử chỉ, lựa chọn và phối hợp tương tác. Trạng thái tương tác tập trung trong một bộ máy trạng thái để quản lý các chế độ như chọn, kéo, nối và hủy. Các delegate QML thể hiện thành phần, kết nối và overlay chẩn đoán. Các render pass riêng xử lý lưới, thành phần, kết nối và nhãn nhằm phân tách trách nhiệm và cho phép tối ưu độc lập.

Thông tin hiệu năng/telemetry được chuyển tới vùng trạng thái, gồm độ trễ ý định và hành động (phân vị p50/p95), số lần từ chối chuyển trạng thái và thời gian dựng lại tuyến. Các số liệu phục vụ quan sát và xác minh vận hành, không tham gia quyết định miền.

## 5. Mô hình dữ liệu logic

### 5.1. Đồ thị

| Thực thể | Trách nhiệm và dữ liệu chính |
|---|---|
| Đồ thị | Định danh, tiêu đề, thành phần bắt đầu, tập thành phần, tập kết nối và thuộc tính mở rộng. |
| Thành phần | Định danh, loại, tiêu đề, tọa độ, thuộc tính, danh tính/phiên bản hợp đồng và metadata snapshot. |
| Kết nối | Định danh, nguồn, đích, nhãn và thuộc tính. Đại diện cho luồng có hướng giữa các thành phần/cổng. |
| Chẩn đoán | Mã ổn định, mức độ, thông điệp và thông tin vị trí/đối tượng liên quan. |
| Schema thuộc tính | Định nghĩa trường có kiểu, nhóm, giá trị mặc định, ràng buộc và lựa chọn. |
| Định nghĩa Graph Component | Gói tái sử dụng gồm định danh/phiên bản, metadata, Graph nội bộ, schema cấu hình, khai báo cổng vào/ra và ánh xạ cổng với các Component/Connection nội bộ. |
| Instance Graph Component | Instance đặt trong Graph cha, tham chiếu định nghĩa Graph Component và lưu cấu hình riêng; hiển thị như một Component thông thường. |

Biểu diễn trao đổi của đồ thị là snapshot đầy đủ, không phụ thuộc đối tượng giao diện. Snapshot là đầu vào phù hợp cho kiểm tra, lưu trữ và triển khai. Khi xuất thành Graph Component, phải tạo bản sao snapshot độc lập; thao tác đóng gói không làm thay đổi Graph nguồn.

### 5.2. Runtime

| Thực thể | Trách nhiệm và dữ liệu chính |
|---|---|
| Runtime descriptor | Định danh runtime và thông tin cần thiết để Editor kết nối/quan sát. |
| Runtime status | Trạng thái vòng đời runtime cùng thông điệp trạng thái. |
| Runtime event | Cập nhật trạng thái, diagnostic hoặc dữ liệu quan sát được gửi tới Editor. |
| Component catalog | Danh mục Component do runtime cung cấp, gồm Component nguyên tử và Graph Component; nguồn discovery còn để mở theo SRD. Graph Component được nhận diện bằng định danh ổn định và phiên bản cụ thể. |
| Graph Component definition | Snapshot Graph nội bộ cùng metadata, schema cấu hình và khai báo/ánh xạ cổng vào-ra dùng để đăng ký và triển khai. |
| Graph Component instance | Tham chiếu định nghĩa và phiên bản Graph Component, kèm định danh instance và cấu hình riêng trong Graph cha. |

## 6. Thiết kế mở rộng

### 6.1. Gói mở rộng

Gói mở rộng là đơn vị đóng gói năng lực miền. Manifest xác định danh tính, phiên bản, yêu cầu tương thích và các năng lực được cung cấp. Startup loader đọc manifest, kiểm tra tương thích, khởi tạo gói và đăng ký provider. Provider không nên phụ thuộc vào widget hoặc trạng thái giao diện.

### 6.2. Hợp đồng provider

Các hợp đồng được chia theo trách nhiệm: cung cấp loại thành phần, chính sách kết nối, schema thuộc tính, xác thực, hành động và ngữ nghĩa thực thi. Registry trung tâm lưu trữ tập hợp hợp đồng đã chấp nhận; adapter chuyển đổi hợp đồng công khai sang API nội bộ khi cần. Việc đăng ký phải trả về lỗi có thể chẩn đoán nếu thiếu năng lực, trùng định danh hoặc không tương thích phiên bản.

### 6.3. Quy tắc khai báo và nạp nóng

Một số provider có thể được tạo từ quy tắc khai báo. Quy trình gồm đọc cấu hình, biên dịch thành biểu diễn quy tắc, kiểm tra tính hợp lệ, sau đó công bố registry runtime mới. Nạp nóng cần giữ trạng thái nhất quán: phiên bản đang dùng tiếp tục phục vụ cho đến khi bộ quy tắc mới được kiểm tra thành công; lỗi biên dịch không làm mất cấu hình hoạt động trước đó.

### 6.4. Graph Component tái sử dụng

Graph Component là một loại Component có định nghĩa được tạo từ snapshot nhất quán của Graph nguồn. Định nghĩa có định danh ổn định, phiên bản bất biến, metadata hiển thị, Graph nội bộ và schema cấu hình. Hệ thống hỗ trợ cả đăng ký vào catalog nội bộ lẫn export/import package portable có version; package chứa definition và dependency cần thiết, được kiểm tra trước khi publish. Kho package dùng chung là nguồn phân giải cho runtime tách tiến trình; catalog quảng bá định danh, phiên bản và metadata, còn runtime tải đúng package từ kho theo chính sách quyền truy cập của ứng dụng chủ.

Người dùng khai báo riêng các data input/output port công khai và các property cấu hình. Data input ánh xạ tới input port nội bộ; data output ánh xạ từ output port nội bộ; property công khai ánh xạ tới property của một Component nội bộ. Mỗi loại có schema và validation riêng. ID cổng/property công khai phải duy nhất; đích ánh xạ phải tồn tại và tương thích kiểu/schema. Không tự suy luận hoặc âm thầm chuyển kiểu khi ánh xạ không hợp lệ.

Graph Component được phép lồng nhau, nhưng dependency giữa các definition phải là DAG. Khi export, import hoặc publish, hệ thống kiểm tra dependency closure và từ chối chu trình trực tiếp/gián tiếp với diagnostic chứa đường dẫn chu trình. Package portable phải mang theo dependency closure hoặc tham chiếu phiên bản dependency được khóa rõ ràng; không được publish package thiếu dependency.

Instance trong Graph cha lưu ID definition cùng chính sách tham chiếu `latest` và cấu hình riêng. Khi mở/validate/chạy, Editor và runtime resolve phiên bản mới nhất hiện có; khi catalog có phiên bản mới, instance tự theo phiên bản mới nhất và Editor thông báo thay đổi. Runtime authoritative: Editor có thể chạy kiểm tra cấu trúc/UI sớm, nhưng Core runtime phải validate lại Graph, package, dependency, schema và ánh xạ theo catalog/kho thực tế trước khi chạy, và kết quả runtime là quyết định cuối cùng. Nếu schema/cổng mới không tương thích, runtime từ chối chạy với diagnostic, không tự chuyển đổi dữ liệu. Do `latest` cho phép thay đổi hành vi sau khi catalog cập nhật, package/version đã resolve và kết quả validation phải được ghi nhận trong snapshot triển khai/runtime để chẩn đoán và tái hiện; Graph nguồn vẫn không bị sửa khi export.

## 7. Thiết kế runtime

### 7.1. Vòng đời

Runtime hỗ trợ các trạng thái dừng, khởi động, hoạt động, dừng và thất bại; thao tác điều khiển trả snapshot trạng thái và mã lỗi. Chế độ có thể chạy nền hoặc nhúng. Thông tin descriptor ràng buộc runtime với phiên bản giao thức và đồ thị cụ thể.

### 7.2. Khởi tạo thực thi

Runtime tiếp nhận Graph, kiểm tra và khởi tạo thực thi. Với mỗi component type, runtime tra cứu definition đã đăng ký, tạo handler qua factory tương ứng và khởi tạo context/state theo contract. Nếu type chưa đăng ký, version không tương thích hoặc không tạo được handler, runtime trả diagnostic và không bắt đầu execution. Process semantics và business behavior vẫn thuộc implementation do ứng dụng tích hợp đăng ký; thread/process và cách lưu trạng thái chưa được chốt trong SRD.

### 7.3. Xử lý và quan sát runtime

Runtime cung cấp trạng thái, diagnostic và event runtime cho Editor. Chi tiết payload, output key, cơ chế điều phối và xử lý lặp vẫn để mở theo các câu hỏi chưa chốt trong SRD.

Khi thực thi Graph Component, runtime resolve `latest` thành version cụ thể từ kho package, kiểm tra dependency closure không chu trình, rồi tạo phạm vi thực thi nội bộ gắn với instance trong Graph cha. Runtime ánh xạ data input/output qua port và cấu hình qua property mapping theo schema riêng. Diagnostic bên trong phải giữ ID instance cha và đường dẫn tới Component/Connection nội bộ để Editor hiển thị tại node ngoài và cho phép điều hướng tới lỗi nội bộ. Runtime từ chối chạy nếu package/dependency không khả dụng, dependency có chu trình, cấu hình không hợp lệ hoặc mapping không tương thích. Version đã resolve được cố định cho lần triển khai hiện tại; cập nhật catalog không thay đổi một lần chạy đang hoạt động.

### 7.4. Trạng thái và lỗi

Runtime quản lý trạng thái và lỗi để phục vụ quan sát. Cơ chế persistence và phục hồi không được quy định tại đây.

## 8. Giao tiếp và hợp đồng

Editor và Core runtime giao tiếp bằng protobuf qua gRPC trên một service hợp nhất `RuntimeService`. Các RPC command/query dùng request/response; service cung cấp RPC lấy snapshot đầy đủ và server-streaming RPC cho runtime event. Phiên bản đầu dùng Local TCP loopback, không xác thực và Core runtime chỉ bind loopback. Khi reconnect, Editor lấy snapshot đầy đủ rồi tiếp tục nhận event mới; không replay event cũ. Protobuf package được version hóa và contract phải tương thích ngược. Chi tiết discovery, schema/version Component, thread/process, Component bị gỡ khỏi catalog và payload/output key trùng tên vẫn chưa chốt theo SRD.

Quy tắc tiến hóa:

1. Không tái sử dụng số field đã phát hành.
2. Thêm field theo hướng tương thích, xác định rõ mặc định khi vắng mặt.
3. Dùng mã lỗi ổn định cho xử lý máy; thông điệp lỗi dành cho chẩn đoán người dùng.
4. Phân biệt định danh loại, định danh component và định danh instance runtime.
5. Giữ lược đồ truyền tải độc lập với kiểu Qt/QML nội bộ.
6. Ghi nhận phiên bản hợp đồng và metadata cần thiết để tái hiện ngữ cảnh triển khai.

## 9. Luồng nghiệp vụ chính

### 9.1. Chỉnh sửa và kiểm tra

1. Ứng dụng tích hợp tạo definition/process handler và gói mở rộng, sau đó đăng ký qua API công khai của Core/Editor.
2. Registry xác thực contract, type/version, factory và provider; chỉ công bố registration hợp lệ.
3. Giao diện yêu cầu danh mục loại và schema thuộc tính để dựng palette/inspector.
4. Người dùng phát sinh ý định tạo, sửa, nối hoặc xóa.
5. Controller kiểm tra quy tắc và bất biến, tạo lệnh chỉnh sửa phù hợp.
6. Lệnh cập nhật mô hình và được ghi vào lịch sử undo/redo.
7. Dịch vụ kiểm tra tạo snapshot, chạy các provider và trả danh sách issue.
8. Giao diện hiển thị issue và cập nhật số liệu kết xuất.

### 9.2. Thực thi và theo dõi runtime

1. Core runtime tiếp nhận Graph và thực thi theo trạng thái runtime.
2. Editor gửi command/query qua `RuntimeService` và nhận response.
3. Editor nhận event runtime qua server streaming.
4. Khi kết nối lại, Editor lấy snapshot đầy đủ rồi tiếp tục nhận event mới; event cũ không được replay.

### 9.3. Catalog Component

Core runtime cung cấp catalog cho Editor. Nguồn discovery, schema/version Component và hành vi khi Component bị gỡ khỏi catalog vẫn là các quyết định chưa chốt trong SRD.

### 9.4. Xuất và sử dụng Graph Component

1. Người dùng chọn export; hệ thống tạo snapshot nhất quán độc lập, không sửa Graph nguồn.
2. Người dùng khai báo metadata, data input/output ports, properties cấu hình và từng mapping nội bộ. Validation kiểm tra schema, kiểu, định danh và Graph nội bộ.
3. Hệ thống thu dependency closure; nếu definition trực tiếp/gián tiếp tạo chu trình hoặc thiếu dependency thì từ chối publish/export portable và trả diagnostic đường dẫn.
4. Khi hợp lệ, hệ thống tạo package versioned bất biến. Người dùng có thể đăng ký package vào catalog nội bộ hoặc export artifact portable; import package cũng phải validate trước khi publish.
5. Package lưu trong kho package dùng chung mà runtime được cấu hình truy cập. Catalog cung cấp ID/version/metadata để Palette tra cứu; runtime dùng ID/version để tải definition và dependency.
6. Editor hiển thị Graph Component trong Palette và hỗ trợ thêm/kéo-thả, chọn, di chuyển, xóa, undo/redo, chỉnh property, nối port, lưu/mở như Component thường. Instance lưu ID và chính sách `latest` cùng cấu hình riêng; khi catalog cập nhật, instance tự resolve version mới nhất và Editor thông báo thay đổi.
7. Trước khi chạy, Core runtime authoritative validate Graph cha, package, dependency, mapping và cấu hình. Runtime resolve `latest` thành version cụ thể và cố định version đó trong lần chạy; lỗi thiếu package hoặc không tương thích trả diagnostic.
8. Diagnostic nội bộ được gắn đường dẫn instance và đối tượng nội bộ, hiển thị tại instance ngoài và hỗ trợ điều hướng vào Graph definition nếu người dùng có quyền truy cập.

## 10. Tính đúng đắn và bất biến

- Định danh thành phần và kết nối duy nhất trong đồ thị.
- Mỗi kết nối phải có nguồn và đích hợp lệ theo chính sách; xóa thành phần phải xử lý các kết nối liên quan theo quy tắc nhất quán.
- Thành phần bắt đầu phải tồn tại trong đồ thị nếu được chỉ định.
- Thao tác tương tác chuẩn không bỏ qua controller và kiểm tra bất biến.
- Snapshot kiểm tra là nhất quán tại thời điểm tạo; provider không sửa trực tiếp đồ thị.
- Registry mở rộng chỉ công bố bộ cấu hình đã xác thực hoàn chỉnh.
- Graph Component được tạo từ snapshot độc lập; export không sửa Graph nguồn. Package versioned bất biến, import/export portable và publish vào catalog đều phải validate.
- Data input/output port và property cấu hình là các interface riêng, có schema/mapping riêng; ID công khai duy nhất, đích mapping tồn tại và tương thích.
- Dependency Graph Component phải là DAG; mọi chu trình trực tiếp/gián tiếp bị từ chối trước publish hoặc triển khai với diagnostic đường dẫn.
- Runtime resolve package/dependency từ kho package dùng chung; thiếu package/dependency phải chặn chạy và trả diagnostic.
- Instance theo chính sách `latest`; catalog update có thể thay đổi version được resolve cho lần chạy tiếp theo và Editor phải thông báo. Một lần chạy đã bắt đầu giữ nguyên version đã resolve.
- Core runtime là nơi authoritative validate trước khi chạy; Editor có thể kiểm tra sớm nhưng không thay thế validation runtime.
- Instance có đủ thao tác UI như Component thường; diagnostic nội bộ giữ đường dẫn từ instance ngoài tới đối tượng nội bộ.
- Contract trao đổi Editor-Core runtime tuân theo protobuf/gRPC và quy tắc reconnect đã nêu tại mục 8.

## 11. Bảo mật và độ tin cậy

- Xem manifest, rule và payload đến từ nguồn bên ngoài là dữ liệu không tin cậy; xác thực schema, kích thước và phiên bản trước khi sử dụng.
- Không thực thi mã mở rộng tùy ý nếu chưa qua chính sách tin cậy/ủy quyền của ứng dụng triển khai.
- Tách lỗi nội bộ khỏi thông tin trả về bên ngoài; không đưa bí mật hoặc dữ liệu nhạy cảm vào diagnostic.
- Ghi log có cấu trúc với định danh tương quan, nhưng giới hạn thời gian lưu và kiểm soát dữ liệu payload.

## 12. Hiệu năng và khả năng mở rộng

- Dùng chỉ mục định danh để tra cứu thành phần/kết nối thường xuyên.
- Gom tín hiệu mô hình khi nhập hoặc cập nhật số lượng lớn.
- Tách các render pass và chỉ dựng lại phần bị ảnh hưởng; đo riêng độ trễ tái định tuyến.
- Thống kê p50/p95 cho luồng tương tác, hành động và định tuyến để nhận diện hồi quy.
- Tối ưu chi phí snapshot kiểm tra bằng cách tái sử dụng dữ liệu bất biến khi có thể, nhưng không làm sai lệch tính nhất quán.

## 13. Chiến lược kiểm thử và xác minh

- **Kiểm thử đơn vị:** mô hình đồ thị, chỉ mục, lệnh undo/redo, registry và dịch vụ kiểm tra.
- **Kiểm thử hợp đồng:** xác minh tương thích manifest, provider và thông điệp protobuf; kiểm tra API QML công khai.
- **Kiểm thử tích hợp:** biên tập/kiểm tra và lưu/đọc Graph qua API thư viện, cập nhật catalog khi đang chạy, triển khai và trao đổi RPC.
- **Kiểm thử Graph Component:** export/import package portable và publish catalog; xác nhận Graph nguồn không đổi; từ chối mapping sai schema/kiểu, package thiếu dependency và chu trình phụ thuộc; runtime resolve package từ kho dùng chung; kiểm tra instance latest nhận version mới cho lần chạy sau nhưng không đổi version của lần chạy đang hoạt động; xác nhận thao tác UI thường, lưu/mở, cấu hình độc lập và diagnostic có đường dẫn nội bộ.
- **Kiểm thử QML:** thao tác kéo/nối, phân xử cử chỉ, biểu mẫu schema và hiển thị chẩn đoán.
- **Kiểm thử runtime/giao tiếp:** command/query, snapshot, server-streaming event và reconnect theo contract protobuf/gRPC.
- **Kiểm thử hồi quy:** xác minh tương thích API/contract công khai và hành vi cập nhật catalog.

## 14. Quyết định thiết kế và giới hạn

- Qt 6/C++/QML là nền tảng của thư viện; SRD không quy định chuẩn phiên bản C++ cụ thể.
- Protobuf/gRPC là hợp đồng giao tiếp bắt buộc; chi tiết ngoài contract đã chốt trong SRD không mặc định là quyết định thiết kế.
- Core runtime có thể chạy riêng, kể cả trên tiến trình nền khác; Editor cung cấp QML module chỉnh sửa/validate và theo dõi runtime.
- Các câu hỏi mở tại SRD mục 10 không được coi là quyết định đã chốt trong SDD.

## 15. Thuật ngữ

| Thuật ngữ | Ý nghĩa |
|---|---|
| Component | Đơn vị chức năng được mô hình hóa trong đồ thị hoặc được thực thi trong runtime. |
| Connection | Liên kết có hướng giữa các component/cổng. |
| Provider | Thành phần mở rộng cung cấp một năng lực theo hợp đồng. |
| Schema | Mô tả có kiểu của thuộc tính và cách trình bày/kiểm tra giá trị. |
| Snapshot | Ảnh chụp dữ liệu độc lập với giao diện tại một thời điểm. |
