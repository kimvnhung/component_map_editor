# Thiết kế chi tiết hệ thống (SDD)

## 1. Mục đích và phạm vi

Tài liệu mô tả thiết kế của Component Map Editor: một nền tảng Qt/QML để mô hình hóa, kiểm tra, lưu trữ và triển khai đồ thị thành phần; đồng thời cung cấp runtime độc lập để thực thi các thành phần theo sự kiện. Thiết kế hướng tới khả năng mở rộng bằng gói mở rộng, ranh giới rõ giữa biên tập và thực thi, và hợp đồng giao tiếp có phiên bản.

Hệ thống gồm ứng dụng biên tập đồ thị, lõi runtime, bộ hợp đồng giao tiếp, các gói mở rộng và ứng dụng minh họa. Trải nghiệm biên tập là nơi tạo và sửa đồ thị; runtime tiếp nhận mô hình triển khai để chạy độc lập. Hai phần trao đổi qua hợp đồng dữ liệu và dịch vụ, không chia sẻ trạng thái giao diện.

## 2. Mục tiêu kiến trúc

- Tách biệt mô hình miền, giao diện, tích hợp mở rộng và thực thi runtime.
- Bảo đảm mọi thay đổi đồ thị tương tác đi qua một ranh giới điều phối có thể kiểm tra và hoàn tác.
- Cho phép bổ sung loại thành phần, chính sách kết nối, lược đồ thuộc tính, quy tắc kiểm tra và ngữ nghĩa thực thi mà không gắn logic miền vào giao diện.
- Chuẩn hóa chẩn đoán kiểm tra để giao diện và tích hợp có thể phân biệt lỗi, cảnh báo và thông tin.
- Hỗ trợ triển khai đồ thị, điều phối sự kiện, giới hạn hàng đợi, chống xử lý lặp và phục hồi trạng thái.
- Duy trì hợp đồng giao tiếp tương thích tiến hóa thông qua protobuf và phiên bản giao thức.

## 3. Bối cảnh và các miền chức năng

### 3.1. Miền biên tập

Người dùng xây dựng đồ thị có định danh, tiêu đề, thành phần, kết nối, vị trí và thuộc tính. Thành phần tham chiếu loại và có thể giữ danh tính/phiên bản của hợp đồng thành phần cùng ảnh chụp metadata. Kết nối có hướng, gắn nguồn, đích, nhãn và thuộc tính. Đồ thị có thể chỉ định thành phần bắt đầu.

### 3.2. Miền mở rộng

Các gói mở rộng công bố năng lực qua manifest và các provider có hợp đồng. Các năng lực bao gồm loại thành phần, chính sách kết nối, lược đồ thuộc tính, xác thực, hành động và ngữ nghĩa thực thi. Bộ đăng ký tập hợp các provider, kiểm tra tính tương thích và cung cấp truy vấn thống nhất cho các dịch vụ miền.

### 3.3. Miền triển khai và runtime

Đồ thị được kiểm tra và chuyển thành cấu trúc triển khai. Runtime khởi tạo actor cho các thể hiện thành phần, nạp handler tương ứng, nhận sự kiện, xếp sự kiện vào mailbox từng actor và điều phối xử lý. Trạng thái, lỗi, từ chối, số liệu và lịch sử vòng đời được quản lý tách khỏi giao diện biên tập.

### 3.4. Miền trình bày

Giao diện QML hiển thị canvas, thành phần, kết nối, bảng thuộc tính, palette, trạng thái kiểm tra và thông tin runtime. Một mặt phẳng hiển thị chuyên dụng đảm nhiệm kết xuất đồ họa và thu thập số liệu hiệu năng. Giao diện gửi ý định thao tác đến lớp điều khiển, thay vì tự ý sửa trực tiếp mô hình trong luồng tương tác chuẩn.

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
                 │ Catalog · Actors   │
                 │ Scheduler · State  │
                 │ Persistence        │
                 └────────────────────┘
```

### 4.1. Mặt tiền ứng dụng

Mặt tiền ứng dụng là điểm truy cập ổn định cho QML và tích hợp biên tập. Nó sở hữu hoặc điều phối các đối tượng đồ thị, registry loại, bộ lệnh hoàn tác, controller, dịch vụ kiểm tra, registry schema, registry tùy chọn động và dịch vụ xuất/nhập. API của mặt tiền tập trung vào thao tác miền tổng quát như tạo, nhân bản, xóa, cập nhật thuộc tính, nối cổng và kiểm tra đồ thị.

### 4.2. Mô hình đồ thị

Mô hình giữ tập hợp thành phần và kết nối cùng các chỉ mục theo định danh để truy vấn hiệu quả. Các đối tượng miền phát tín hiệu khi thêm, xóa hoặc thay đổi. Cập nhật theo lô gom tín hiệu nhằm tránh giao diện dựng lại nhiều lần trong quá trình nhập hoặc thay thế đồ thị. Định danh phải duy nhất trong phạm vi đồ thị; tham chiếu kết nối phải trỏ tới thành phần tồn tại.

### 4.3. Điều khiển chỉnh sửa và hoàn tác

Controller là cổng ghi mặc định cho thao tác tương tác. Trước khi áp dụng thay đổi, controller có thể kiểm tra ý định, áp chính sách miền và gọi bộ kiểm tra bất biến. Các thao tác có thể hoàn tác được biểu diễn thành lệnh; UndoStack là nguồn sự thật cho lịch sử undo/redo. Việc tách ý định khỏi lệnh thực thi cho phép đo độ trễ, từ chối thao tác không hợp lệ và giữ quy tắc chỉnh sửa nhất quán.

### 4.4. Dịch vụ miền

- **Kiểm tra đồ thị:** tạo ảnh chụp dữ liệu ổn định và chuyển cho các provider. Kết quả gồm danh sách issue có mã, thông điệp, mức độ và ngữ cảnh. Kết quả tổng hợp không hợp lệ khi có lỗi; cảnh báo vẫn được giữ để UI trình bày.
- **Chính sách và loại:** registry tra cứu mô tả loại, chuẩn hóa dữ liệu kết nối và quyết định khả năng nối giữa các cổng.
- **Schema thuộc tính:** mô tả trường, nhóm, kiểu dữ liệu, ràng buộc và tùy chọn động để giao diện dựng biểu mẫu nhất quán.
- **Định tuyến:** tính tuyến kết nối, ưu tiên đường đi trực giao và cung cấp số liệu tái tính toán cho lớp kết xuất.
- **Xuất/nhập:** chuyển đổi mô hình biên tập thành biểu diễn trao đổi có cấu trúc; quá trình nhập cần xác thực dữ liệu và cập nhật theo lô.
- **Triển khai:** chuyển đồ thị hợp lệ thành mô hình triển khai, kiểm tra topology và chuẩn bị thông tin actor/route cho runtime.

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

Biểu diễn trao đổi của đồ thị là snapshot đầy đủ, không phụ thuộc đối tượng giao diện. Snapshot là đầu vào phù hợp cho kiểm tra, lưu trữ và triển khai.

### 5.2. Runtime

| Thực thể | Trách nhiệm và dữ liệu chính |
|---|---|
| Runtime descriptor | Định danh runtime, phiên bản giao thức, phiên bản đồ thị và chế độ chạy. |
| Runtime status | Trạng thái vòng đời stopped/starting/running/stopping/failed cùng thông điệp trạng thái. |
| Actor | Một thể hiện thành phần đang chạy, handler, trạng thái xử lý và mailbox riêng. |
| Event | Định danh sự kiện, khóa idempotency, kiểu thông điệp, đích và payload. |
| Route | Quy tắc chuyển tiếp sự kiện giữa các actor theo topology triển khai. |
| State record | Dữ liệu trạng thái của thể hiện thành phần, phục vụ xử lý và khôi phục. |
| Failure/rejection | Ghi nhận lỗi thực thi hoặc sự kiện bị từ chối, bao gồm mã nguyên nhân và ngữ cảnh tuyến/hàng đợi. |
| Discovery lifecycle | Sự kiện đăng ký, làm mới, không khả dụng, từ chối hoặc gỡ bỏ component được khám phá. |

## 6. Thiết kế mở rộng

### 6.1. Gói mở rộng

Gói mở rộng là đơn vị đóng gói năng lực miền. Manifest xác định danh tính, phiên bản, yêu cầu tương thích và các năng lực được cung cấp. Startup loader đọc manifest, kiểm tra tương thích, khởi tạo gói và đăng ký provider. Provider không nên phụ thuộc vào widget hoặc trạng thái giao diện.

### 6.2. Hợp đồng provider

Các hợp đồng được chia theo trách nhiệm: cung cấp loại thành phần, chính sách kết nối, schema thuộc tính, xác thực, hành động và ngữ nghĩa thực thi. Registry trung tâm lưu trữ tập hợp hợp đồng đã chấp nhận; adapter chuyển đổi hợp đồng công khai sang API nội bộ khi cần. Việc đăng ký phải trả về lỗi có thể chẩn đoán nếu thiếu năng lực, trùng định danh hoặc không tương thích phiên bản.

### 6.3. Quy tắc khai báo và nạp nóng

Một số provider có thể được tạo từ quy tắc khai báo. Quy trình gồm đọc cấu hình, biên dịch thành biểu diễn quy tắc, kiểm tra tính hợp lệ, sau đó công bố registry runtime mới. Nạp nóng cần giữ trạng thái nhất quán: phiên bản đang dùng tiếp tục phục vụ cho đến khi bộ quy tắc mới được kiểm tra thành công; lỗi biên dịch không làm mất cấu hình hoạt động trước đó.

## 7. Thiết kế runtime

### 7.1. Vòng đời

Runtime hỗ trợ các trạng thái dừng, khởi động, hoạt động, dừng và thất bại; thao tác điều khiển trả snapshot trạng thái và mã lỗi. Chế độ có thể chạy nền hoặc nhúng. Thông tin descriptor ràng buộc runtime với phiên bản giao thức và đồ thị cụ thể.

### 7.2. Khởi tạo thực thi

Khi khởi động, runtime nạp mô hình triển khai, xác thực topology, giải quyết loại/handler cho từng actor và khởi tạo state store. Nếu không thể giải quyết một handler bắt buộc, khởi động thất bại có chẩn đoán thay vì chạy một đồ thị thiếu thành phần.

### 7.3. Xử lý sự kiện

Sự kiện được gửi đến mailbox giới hạn dung lượng của actor đích. Scheduler lấy actor sẵn sàng và gọi handler, tránh để một actor độc chiếm toàn bộ luồng xử lý. Khi mailbox đầy hoặc đích không hợp lệ, runtime từ chối sự kiện và ghi nhận mã nguyên nhân, độ sâu hàng đợi và tuyến liên quan. API công bố sự kiện có thể trả kết quả chấp nhận, sự kiện trùng lặp hoặc lỗi.

Khóa idempotency được kết hợp với fingerprint yêu cầu. Kết quả đã hoàn tất có thể được nhận diện để tránh thực thi lặp; cùng khóa nhưng payload khác phải được phát hiện là xung đột, không được âm thầm coi là cùng yêu cầu.

### 7.4. Trạng thái, lỗi và phục hồi

Runtime lưu trạng thái thành phần và dữ liệu cần thiết để khôi phục. Nhật ký lỗi, nhật ký từ chối và bộ đếm xử lý hỗ trợ vận hành. Phục hồi phải kiểm tra tính nhất quán của dữ liệu bền vững, khôi phục trạng thái actor và xử lý an toàn các yêu cầu idempotency còn dang dở theo chính sách đã định. SQLite là lựa chọn lưu trữ bền vững hiện tại; lõi miền cần giữ ranh giới để không phụ thuộc trực tiếp vào giao diện.

## 8. Giao tiếp và hợp đồng

Các thông điệp protobuf là hợp đồng trao đổi giữa tiến trình biên tập, runtime và dịch vụ bên ngoài. Hợp đồng bao gồm snapshot đồ thị, thành phần/kết nối, triển khai, điều khiển runtime, truy vấn catalog, sự kiện và lifecycle discovery. Dịch vụ RPC thực hiện các thao tác qua biên tiến trình; phiên bản protocol và contract được thương lượng hoặc kiểm tra khi kết nối.

Quy tắc tiến hóa:

1. Không tái sử dụng số field đã phát hành.
2. Thêm field theo hướng tương thích, xác định rõ mặc định khi vắng mặt.
3. Dùng mã lỗi ổn định cho xử lý máy; thông điệp lỗi dành cho chẩn đoán người dùng.
4. Phân biệt định danh loại, định danh component và định danh instance runtime.
5. Giữ lược đồ truyền tải độc lập với kiểu Qt/QML nội bộ.
6. Ghi nhận phiên bản hợp đồng và metadata cần thiết để tái hiện ngữ cảnh triển khai.

## 9. Luồng nghiệp vụ chính

### 9.1. Chỉnh sửa và kiểm tra

1. Gói mở rộng được nạp, xác thực tương thích và đăng ký provider.
2. Giao diện yêu cầu danh mục loại và schema thuộc tính để dựng palette/inspector.
3. Người dùng phát sinh ý định tạo, sửa, nối hoặc xóa.
4. Controller kiểm tra quy tắc và bất biến, tạo lệnh chỉnh sửa phù hợp.
5. Lệnh cập nhật mô hình và được ghi vào lịch sử undo/redo.
6. Dịch vụ kiểm tra tạo snapshot, chạy các provider và trả danh sách issue.
7. Giao diện hiển thị issue và cập nhật số liệu kết xuất.

### 9.2. Triển khai và thực thi

1. Đồ thị được kiểm tra và chuyển thành mô hình triển khai.
2. Runtime nhận mô hình, kiểm tra tương thích và khởi tạo actor/handler.
3. Runtime chuyển trạng thái sang hoạt động sau khi khởi tạo thành công.
4. Sự kiện được nhận, kiểm tra idempotency và đưa vào mailbox đích.
5. Scheduler gọi handler, cập nhật state và phát tiếp sự kiện theo route.
6. Lỗi, từ chối và số liệu được lưu/quan sát; runtime có thể dừng hoặc phục hồi theo yêu cầu.

### 9.3. Khám phá component

Nguồn component có thể là nội bộ, tệp hoặc mạng. Catalog hợp nhất danh mục, kiểm tra hợp đồng và trạng thái khả dụng. Truy vấn có thể lọc theo phiên bản hợp đồng, danh tính, nguồn, trạng thái và danh mục. Thay đổi vòng đời được ghi thành sự kiện có phân trang/truy vấn lịch sử và có thể được phát theo batch tới subscriber.

## 10. Tính đúng đắn và bất biến

- Định danh thành phần và kết nối duy nhất trong đồ thị.
- Mỗi kết nối phải có nguồn và đích hợp lệ theo chính sách; xóa thành phần phải xử lý các kết nối liên quan theo quy tắc nhất quán.
- Thành phần bắt đầu phải tồn tại trong đồ thị nếu được chỉ định.
- Thao tác tương tác chuẩn không bỏ qua controller và kiểm tra bất biến.
- Snapshot kiểm tra là nhất quán tại thời điểm tạo; provider không sửa trực tiếp đồ thị.
- Runtime chỉ hoạt động khi mọi actor bắt buộc có handler hợp lệ.
- Mailbox có giới hạn; áp lực ngược phải dẫn đến từ chối có ghi nhận, không tăng bộ nhớ vô hạn.
- Mỗi sự kiện có định danh/khóa chống lặp; kết quả idempotency phải được lưu nhất quán với trạng thái xử lý.
- Registry mở rộng chỉ công bố bộ cấu hình đã xác thực hoàn chỉnh.

## 11. Bảo mật và độ tin cậy

- Xem manifest, rule và payload đến từ nguồn bên ngoài là dữ liệu không tin cậy; xác thực schema, kích thước và phiên bản trước khi sử dụng.
- Áp dụng giới hạn kích thước payload, mailbox, số lượng sự kiện và thời gian thực thi handler.
- Không thực thi mã mở rộng tùy ý nếu chưa qua chính sách tin cậy/ủy quyền của ứng dụng triển khai.
- Tách lỗi nội bộ khỏi thông tin trả về bên ngoài; không đưa bí mật hoặc dữ liệu nhạy cảm vào diagnostic.
- Ghi log có cấu trúc với định danh tương quan, nhưng giới hạn thời gian lưu và kiểm soát dữ liệu payload.
- Khi lưu bền vững, dùng giao dịch cho các thay đổi liên quan trạng thái, idempotency và lịch sử sự kiện.

## 12. Hiệu năng và khả năng mở rộng

- Dùng chỉ mục định danh để tra cứu thành phần/kết nối thường xuyên.
- Gom tín hiệu mô hình khi nhập hoặc cập nhật số lượng lớn.
- Tách các render pass và chỉ dựng lại phần bị ảnh hưởng; đo riêng độ trễ tái định tuyến.
- Duy trì mailbox hữu hạn và scheduler có thể cấu hình mức đồng thời.
- Thống kê p50/p95 cho luồng tương tác, hành động và định tuyến để nhận diện hồi quy.
- Tối ưu chi phí snapshot kiểm tra bằng cách tái sử dụng dữ liệu bất biến khi có thể, nhưng không làm sai lệch tính nhất quán.
- Cho phép tăng năng lực runtime theo số actor/worker mà không thay đổi hợp đồng đồ thị.

## 13. Chiến lược kiểm thử và xác minh

- **Kiểm thử đơn vị:** mô hình đồ thị, chỉ mục, lệnh undo/redo, registry, compiler quy tắc, router, scheduler, idempotency và persistence.
- **Kiểm thử hợp đồng:** xác minh tương thích manifest, provider và thông điệp protobuf; kiểm tra API QML công khai.
- **Kiểm thử tích hợp:** nạp gói mở rộng, biên tập/kiểm tra đồ thị, xuất/nhập, triển khai và trao đổi RPC.
- **Kiểm thử QML:** thao tác kéo/nối, phân xử cử chỉ, biểu mẫu schema và hiển thị chẩn đoán.
- **Kiểm thử phục hồi:** dừng/khởi động lại runtime, khôi phục state, xử lý sự kiện lặp và lỗi persistence.
- **Kiểm thử hiệu năng:** đồ thị lớn, tái định tuyến, tốc độ phát sự kiện, giới hạn mailbox và độ trễ p50/p95.
- **Kiểm thử hồi quy:** bộ kiểm thử tương thích di trú và baseline dữ liệu schema.

## 14. Quyết định thiết kế và giới hạn

- Qt 6/QML/C++17 cung cấp mô hình đối tượng, giao diện khai báo và tích hợp native.
- Protobuf/gRPC dùng cho hợp đồng và giao tiếp giữa tiến trình; SQLite hỗ trợ persistence runtime.
- Runtime là dịch vụ độc lập về trách nhiệm, không phải phần mở rộng của giao diện biên tập.
- Provider-backed validation cho phép thay đổi quy tắc theo miền; cấu hình không provider cần có hành vi mặc định rõ ràng.
- Một số năng lực (như thực thi nền, mở rộng đồng thời và khám phá qua mạng) có thể được bật theo cấu hình triển khai.
- Giao diện hiện tập trung vào biên tập đồ thị; điều khiển thực thi và trạng thái runtime được tích hợp qua dịch vụ/hợp đồng riêng.

## 15. Thuật ngữ

| Thuật ngữ | Ý nghĩa |
|---|---|
| Component | Đơn vị chức năng được mô hình hóa trong đồ thị hoặc được thực thi trong runtime. |
| Connection | Liên kết có hướng giữa các component/cổng. |
| Provider | Thành phần mở rộng cung cấp một năng lực theo hợp đồng. |
| Schema | Mô tả có kiểu của thuộc tính và cách trình bày/kiểm tra giá trị. |
| Snapshot | Ảnh chụp dữ liệu độc lập với giao diện tại một thời điểm. |
| Actor | Thể hiện runtime của một component, có handler và mailbox riêng. |
| Route | Quy tắc chuyển tiếp sự kiện trong topology triển khai. |
| Idempotency | Bảo đảm yêu cầu lặp cùng khóa không gây thực thi lặp ngoài ý muốn. |
