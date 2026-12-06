# Bãi đỗ xe mini thông minh ESP32

Mô hình 3 ô đỗ dùng ESP32, OLED, hai servo cổng, cảm biến, LED và còi. Có mô phỏng Wokwi, Blynk, MQTT (EMQX), Node-RED và cảnh báo Telegram.

## Thành phần và luồng hoạt động

- Firmware: `src/main.cpp`; cấu hình PlatformIO: `platformio.ini`; sơ đồ Wokwi: `diagram.json` và `wokwi.toml`.
- ESP32 xuất JSON lên MQTT `smartparking/data`; Node-RED xử lý cảnh báo Telegram và có nhánh đồng bộ Blynk. ESP32 cũng cập nhật Blynk trực tiếp.
- Điều khiển: Blynk V5 trực tiếp đến ESP32, hoặc Node-RED gửi `OPEN_ENTRY` / `OPEN_EXIT` qua `smartparking/control`. Chỉ chọn **một** đường điều khiển V5 để tránh lệnh trùng: flow Node-RED có nhánh polling V5; hãy tắt nhánh này khi firmware kết nối Blynk trực tiếp. Tương tự, có thể tắt nhánh Node-RED cập nhật V1–V4 khi dùng cập nhật trực tiếp.
- Node-RED import `node-red/flow.json`. Đây là bản làm sạch từ flow đồ án; cấu hình dịch vụ và bí mật phải nhập lại.

## Chạy firmware / Wokwi

1. Cài VS Code, PlatformIO và tiện ích Wokwi. Sao chép `include/config.example.h` thành `include/config.h`.
2. Điền Blynk template ID, tên và device auth token; Wi-Fi; host, cổng, username và password MQTT. File `config.h` được git ignore, không đưa lên GitHub. Wokwi dùng `Wokwi-GUEST` và mật khẩu rỗng.
3. Mở thư mục bằng PlatformIO, build môi trường `esp32dev`; chạy Wokwi sau khi build. Serial monitor 115200 baud.
4. `AUTO_SLOT_SIMULATION` trong firmware mặc định `true`: xe vào/ra tự thay đổi ô. Đặt `false` khi đọc cảm biến từng ô. Sơ đồ Wokwi dùng PIR cổng mức HIGH; phần cứng thật cần chỉnh loại cảm biến, mức kích hoạt và kiểm tra nguồn/dây.

## Blynk

Tạo template/device, lấy thông tin điền vào cấu hình. Tạo datastream Integer:

| Pin | Ý nghĩa | Giới hạn |
| --- | --- | --- |
| V1 | Số ô trống | 0–3 |
| V2, V3, V4 | Ô 1, 2, 3: 1 có xe, 0 trống | 0–1 |
| V5 | Nút mở cổng vào | 0–1 |

Dashboard gợi ý: Gauge V1, LED V2–V4, Button V5 và biểu đồ V1. Firmware tự đưa V5 về 0 sau khi thực hiện lệnh.

## Node-RED, MQTT và Telegram

1. Cài Node-RED và `node-red-contrib-telegrambot` (flow gốc dùng 19.0.3), chạy `node-red`, mở `http://localhost:1880`, Import `node-red/flow.json`.
2. Cấu hình MQTT broker trong node: host EMQX, port 8883, TLS và tài khoản; sửa server name trong TLS config thành host thực. Thiết lập xác thực broker và quyền topic phù hợp.
3. Tạo bot qua BotFather, cấu hình token trong Telegram bot config node; lấy chat ID của cuộc trò chuyện. Thiết lập biến môi trường `TELEGRAM_CHAT_ID` cho tiến trình Node-RED trước khi khởi động. Khi bãi đầy flow gửi một cảnh báo, reset khi có chỗ trở lại.
4. Nếu dùng nhánh Blynk của Node-RED, đặt biến môi trường `BLYNK_TOKEN` và tùy chọn `BLYNK_SERVER` (mặc định `blynk.cloud`) trước khi khởi động. Node cấu hình tự chạy khi khởi động. Không chia sẻ token hoặc URL API chứa token.
5. Deploy, kiểm tra MQTT connected và debug. Các node inject Open Entry / Open Exit gửi lệnh MQTT. Telegram receiver trong flow gốc chỉ ghi debug, không điều khiển cổng.

Payload ví dụ: `{"event":"HEARTBEAT","total_slots":3,"available_slots":1,"occupied_slots":2,"slot1":true,"slot2":true,"slot3":false}`. Các sự kiện gồm SYSTEM_BOOT, SLOT_CHANGED, HEARTBEAT, GATE_ENTRY_OPEN/CLOSED, GATE_EXIT_OPEN/CLOSED, GATE_ENTRY_BLOCKED_FULL và GATE_EXIT_BLOCKED_EMPTY.

## Kiểm thử và giới hạn

`test/` chứa kịch bản và sơ đồ Wokwi được tìm thấy trong bản đồ án; `test/middleware-test-results.txt` là kết quả do nhóm ghi trước đây, không phải kết quả chạy lại hiện tại. Cần kiểm tra lại với dịch vụ và thông tin đăng nhập riêng; kiểm thử thực tế trên phần cứng chưa được xác nhận. Firmware hiện dùng `setInsecure()` cho MQTT TLS, tức không xác thực chứng chỉ broker; cần cấu hình CA đáng tin cậy trước khi triển khai thực tế. Các vòng chờ kết nối có thể chặn hoạt động khi mạng hoặc MQTT mất kết nối.
