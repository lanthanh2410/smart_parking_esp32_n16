# 🚗 SMART PARKING SYSTEM

## Hệ thống bãi đỗ xe mini thông minh sử dụng ESP32

Hệ thống bãi đỗ xe mini thông minh được xây dựng nhằm mô phỏng quá trình quản lý xe ra vào và theo dõi trạng thái chỗ đỗ theo thời gian thực.

Dự án sử dụng **ESP32** làm bộ điều khiển trung tâm, kết hợp với cảm biến, servo, màn hình OLED, đèn LED và còi để mô phỏng hoạt động của một bãi đỗ xe có **3 vị trí**.

Bên cạnh chức năng hoạt động tại chỗ, hệ thống còn kết nối với các nền tảng IoT để giám sát và điều khiển từ xa:

- **Wokwi**: mô phỏng phần cứng và kiểm tra hoạt động của hệ thống.
- **MQTT / EMQX Cloud**: truyền nhận dữ liệu giữa ESP32 và các thành phần trong hệ thống.
- **Node-RED**: xử lý dữ liệu trung gian, gửi thông báo và hỗ trợ điều khiển.
- **Blynk**: hiển thị thông tin bãi xe và mở cổng từ xa.
- **Telegram**: gửi cảnh báo khi bãi xe đã đầy.

> Dự án được xây dựng và kiểm thử chủ yếu trên môi trường mô phỏng Wokwi. Khi triển khai trên mô hình vật lý, cần kiểm tra lại cảm biến, nguồn điện, servo, kết nối mạng và các thông số phần cứng thực tế.

---

## 📑 Mục lục

1. [Giới thiệu dự án](#-giới-thiệu-dự-án)
2. [Mục tiêu](#-mục-tiêu)
3. [Chức năng chính](#-chức-năng-chính)
4. [Kiến trúc hệ thống](#-kiến-trúc-hệ-thống)
5. [Công nghệ sử dụng](#-công-nghệ-sử-dụng)
6. [Phần cứng](#-phần-cứng)
7. [Sơ đồ kết nối ESP32](#-sơ-đồ-kết-nối-esp32)
8. [Nguyên lý hoạt động](#-nguyên-lý-hoạt-động)
9. [Cấu trúc thư mục](#-cấu-trúc-thư-mục)
10. [Hướng dẫn cài đặt](#-hướng-dẫn-cài-đặt)
11. [Cấu hình Blynk](#-cấu-hình-blynk)
12. [Cấu hình MQTT](#-cấu-hình-mqtt)
13. [Cấu hình Node-RED](#-cấu-hình-node-red)
14. [Cấu hình Telegram](#-cấu-hình-telegram)
15. [Chạy mô phỏng Wokwi](#-chạy-mô-phỏng-wokwi)
16. [Kiểm thử hệ thống](#-kiểm-thử-hệ-thống)
17. [Các vấn đề cần lưu ý](#-các-vấn-đề-cần-lưu-ý)
18. [Hướng phát triển](#-hướng-phát-triển)
19. [Thông tin nhóm](#-thông-tin-nhóm)

---

## 📌 Giới thiệu dự án

Trong các bãi đỗ xe truyền thống, việc theo dõi số lượng xe và xác định chỗ trống thường được thực hiện thủ công. Điều này có thể gây mất thời gian, khó quản lý khi số lượng xe tăng và không cung cấp được thông tin từ xa.

Dự án **Smart Parking System** mô phỏng một giải pháp quản lý bãi đỗ xe thông minh với các chức năng cơ bản:

- Theo dõi số lượng vị trí còn trống.
- Nhận biết trạng thái của từng ô đỗ.
- Điều khiển cổng vào và cổng ra.
- Hiển thị trạng thái trực tiếp trên màn hình OLED.
- Giám sát bãi xe qua ứng dụng Blynk.
- Trao đổi dữ liệu giữa các thiết bị thông qua MQTT.
- Gửi thông báo Telegram khi bãi xe đầy.
- Hỗ trợ điều khiển cổng từ Node-RED và Blynk.

Mô hình hiện tại được thiết kế cho **3 vị trí đỗ xe**.

---

## 🎯 Mục tiêu

### Mục tiêu tổng quát

Xây dựng mô hình bãi đỗ xe mini có khả năng giám sát, điều khiển và truyền dữ liệu qua Internet dựa trên nền tảng ESP32 và công nghệ IoT.

### Mục tiêu cụ thể

- Xây dựng mô hình có cổng vào, cổng ra và 3 ô đỗ xe.
- Tự động cập nhật số chỗ trống khi xe vào hoặc ra.
- Hiển thị trạng thái bãi xe trên màn hình OLED.
- Sử dụng đèn LED và còi để thông báo trạng thái.
- Đưa dữ liệu bãi xe lên hệ thống MQTT.
- Giám sát dữ liệu từ xa thông qua Blynk.
- Gửi cảnh báo qua Telegram khi bãi xe đầy.
- Cho phép mở cổng từ xa.
- Mô phỏng và kiểm tra hoạt động trên Wokwi.

---

## ✨ Chức năng chính

### 1. Giám sát trạng thái bãi đỗ

Hệ thống theo dõi:

- Tổng số vị trí đỗ.
- Số vị trí còn trống.
- Số vị trí đang có xe.
- Trạng thái của từng vị trí: Slot 1, Slot 2 và Slot 3.

Thông tin được cập nhật trên:

- Màn hình OLED.
- Blynk Dashboard.
- MQTT.
- Node-RED.

### 2. Điều khiển cổng vào

Khi phát hiện xe tại cổng vào:

- Nếu còn chỗ trống, hệ thống mở cổng cho xe vào.
- Sau một khoảng thời gian, cổng tự đóng.
- Trạng thái bãi xe được cập nhật.

Nếu bãi xe đã đầy:

- Hệ thống phát tín hiệu cảnh báo.
- Đèn đỏ sáng.
- Màn hình OLED hiển thị trạng thái bãi đầy.
- Cổng vào không tự động mở theo cảm biến.

Firmware hiện có chức năng mở cổng từ xa ngay cả khi bãi đầy. Vì vậy, cần kiểm tra và cân nhắc trước khi sử dụng chức năng này trên mô hình thực tế.

### 3. Điều khiển cổng ra

Khi phát hiện xe tại cổng ra:

- Nếu trong bãi đang có xe, cổng ra được mở.
- Sau một khoảng thời gian, cổng tự đóng.
- Trạng thái bãi xe được cập nhật.

Nếu bãi đang trống:

- Hệ thống không mở cổng theo quy trình thông thường.
- Còi phát tín hiệu thông báo.

### 4. Hiển thị bằng OLED, LED và còi

- **OLED**: hiển thị số chỗ trống và trạng thái từng ô.
- **LED xanh**: bãi xe còn chỗ trống.
- **LED đỏ**: bãi xe đã đầy.
- **Còi**: phát tín hiệu khi xe vào, xe ra hoặc khi có tình huống cần cảnh báo.

### 5. Giám sát qua Blynk

Ứng dụng Blynk cho phép:

- Xem số chỗ trống.
- Xem trạng thái từng ô đỗ.
- Theo dõi sự thay đổi dữ liệu theo thời gian.
- Mở cổng vào từ xa thông qua nút điều khiển.

### 6. Cảnh báo Telegram

Khi số chỗ trống bằng `0`, Node-RED gửi thông báo đến cuộc trò chuyện Telegram đã cấu hình.

Để tránh gửi tin nhắn liên tục:

- Khi bãi vừa đầy, hệ thống gửi một cảnh báo.
- Trong thời gian bãi vẫn đầy, các bản tin tiếp theo không tạo cảnh báo lặp.
- Khi bãi có chỗ trống trở lại, trạng thái cảnh báo được đặt lại.
- Nếu bãi đầy lần nữa, hệ thống có thể gửi cảnh báo mới.

### 7. Điều khiển qua MQTT

Hệ thống nhận lệnh từ topic điều khiển MQTT để mở cổng:

- `OPEN_ENTRY`: mở cổng vào.
- `OPEN_EXIT`: mở cổng ra.

---

## 🏗️ Kiến trúc hệ thống

### Luồng giám sát và cảnh báo

```text
                 CẢM BIẾN / CÔNG TẮC
                          │
                          ▼
                    ┌───────────┐
                    │   ESP32   │
                    └─────┬─────┘
                          │
              ┌───────────┼────────────┐
              │           │            │
              ▼           ▼            ▼
           OLED        Blynk       MQTT Broker
           LED        Dashboard        EMQX
           Còi                          │
                                        ▼
                                    Node-RED
                                        │
                             ┌──────────┴──────────┐
                             ▼                     ▼
                         Telegram           Blynk API
                         cảnh báo          nhánh tùy chọn
```

### Luồng điều khiển cổng

```text
Blynk V5 ───────────────────────────────► ESP32 ──► Servo cổng vào

Node-RED ──► MQTT: smartparking/control ─► ESP32 ──► Servo cổng vào / ra
```

Flow Node-RED gốc còn có nhánh đọc Blynk V5 theo chu kỳ rồi gửi lệnh MQTT. Tuy nhiên, firmware hiện tại cũng nhận V5 trực tiếp từ Blynk.

> **Lưu ý:** Khi ESP32 đã điều khiển V5 trực tiếp, nên tắt nhánh Node-RED đọc V5 để tránh gửi lệnh trùng. Tương tự, có thể tắt nhánh Node-RED cập nhật V1–V4 nếu đã dùng ESP32 cập nhật trực tiếp.

---

## 🛠️ Công nghệ sử dụng

| Thành phần | Công nghệ / công cụ | Vai trò |
|---|---|---|
| Bộ điều khiển | ESP32 | Đọc trạng thái và điều khiển thiết bị |
| Ngôn ngữ | C++ / Arduino framework | Lập trình firmware |
| Môi trường phát triển | Visual Studio Code + PlatformIO | Viết, build và nạp chương trình |
| Mô phỏng | Wokwi | Mô phỏng ESP32 và linh kiện |
| Giao thức truyền thông | MQTT | Trao đổi dữ liệu và lệnh điều khiển |
| MQTT Broker | EMQX Cloud | Trung gian truyền nhận bản tin MQTT |
| Xử lý trung gian | Node-RED | Xử lý dữ liệu và kết nối dịch vụ |
| Giám sát | Blynk | Dashboard và điều khiển từ xa |
| Cảnh báo | Telegram Bot | Gửi thông báo khi bãi đầy |
| Hiển thị | OLED SSD1306 | Hiển thị trạng thái tại mô hình |

### Thư viện firmware

Các thư viện chính được khai báo trong `platformio.ini`:

- Adafruit SSD1306.
- Adafruit GFX Library.
- ESP32Servo.
- PubSubClient.
- ArduinoJson.
- Blynk.

---

## 🔩 Phần cứng

### Danh sách linh kiện

| STT | Linh kiện | Số lượng trong mô hình | Chức năng |
|---:|---|---:|---|
| 1 | ESP32 DevKit | 1 | Bộ điều khiển trung tâm |
| 2 | Màn hình OLED SSD1306 I2C | 1 | Hiển thị thông tin bãi xe |
| 3 | Servo | 2 | Điều khiển cổng vào và cổng ra |
| 4 | Cảm biến phát hiện tại cổng | 2 | Phát hiện xe tại cổng vào / ra |
| 5 | Công tắc / cảm biến vị trí đỗ | 3 | Mô phỏng hoặc đọc trạng thái 3 ô đỗ |
| 6 | LED xanh | 1 | Báo bãi còn chỗ |
| 7 | LED đỏ | 1 | Báo bãi đã đầy |
| 8 | Buzzer | 1 | Phát tín hiệu âm thanh |
| 9 | Điện trở | 2 | Hạn dòng cho LED |
| 10 | Breadboard và dây nối | Theo nhu cầu | Kết nối mạch |

> Trong sơ đồ Wokwi hiện tại, cảm biến tại cổng được mô phỏng bằng **PIR motion sensor**. Tên biến trong firmware có chứa `IR`, nhưng loại cảm biến thực tế và mức tín hiệu cần được đối chiếu khi lắp mô hình.

---

## 🔌 Sơ đồ kết nối ESP32

### 1. Kết nối các thiết bị

| Thiết bị | Tín hiệu | GPIO ESP32 |
|---|---|---:|
| Servo cổng vào | PWM | GPIO 18 |
| Servo cổng ra | PWM | GPIO 19 |
| Cảm biến cổng vào | OUT | GPIO 13 |
| Cảm biến cổng ra | OUT | GPIO 14 |
| Ô đỗ 1 | Tín hiệu | GPIO 23 |
| Ô đỗ 2 | Tín hiệu | GPIO 32 |
| Ô đỗ 3 | Tín hiệu | GPIO 33 |
| LED xanh | Tín hiệu qua điện trở | GPIO 25 |
| LED đỏ | Tín hiệu qua điện trở | GPIO 26 |
| Buzzer | Tín hiệu | GPIO 27 |
| OLED | SDA | GPIO 21 |
| OLED | SCL | GPIO 22 |

### 2. Kết nối nguồn

Theo sơ đồ Wokwi:

- OLED sử dụng nguồn `3V3`.
- Các servo và cảm biến trong sơ đồ được nối vào đường nguồn `5V`.
- Các linh kiện sử dụng chung đường `GND`.

> Với phần cứng thật, cần kiểm tra điện áp hoạt động của từng linh kiện, nguồn cấp cho servo, dòng tiêu thụ và mức điện áp tín hiệu đưa vào ESP32. Sơ đồ mô phỏng không thay thế cho việc kiểm tra mạch thực tế.

### 3. Địa chỉ OLED

Màn hình OLED trong chương trình sử dụng địa chỉ I2C:

```text
0x3C
```

Nếu màn hình thực tế không hiển thị, cần kiểm tra lại:

- Chân SDA và SCL.
- Nguồn và GND.
- Địa chỉ I2C của màn hình.
- Loại màn hình và thư viện sử dụng.

---

## ⚙️ Nguyên lý hoạt động

### 1. Khi hệ thống khởi động

ESP32 thực hiện các bước:

1. Khởi tạo các chân GPIO.
2. Khởi tạo servo cổng vào và cổng ra.
3. Đưa servo về vị trí đóng.
4. Khởi tạo màn hình OLED.
5. Kết nối Wi-Fi.
6. Kết nối Blynk.
7. Kết nối MQTT Broker.
8. Đăng ký nhận lệnh điều khiển.
9. Gửi trạng thái khởi động lên MQTT.

### 2. Khi xe đi vào

```text
Phát hiện xe tại cổng vào
            │
            ▼
    Kiểm tra chỗ trống
       ┌────┴────┐
       │         │
    Còn chỗ     Đã đầy
       │         │
       ▼         ▼
   Mở cổng    Cảnh báo
       │      Không mở tự động
       ▼
   Đóng cổng
       │
       ▼
Cập nhật trạng thái bãi xe
       │
       ├──► OLED / LED
       ├──► Blynk
       └──► MQTT / Node-RED
```

### 3. Khi xe đi ra

```text
Phát hiện xe tại cổng ra
            │
            ▼
  Kiểm tra bãi có xe hay không
       ┌────┴────┐
       │         │
      Có xe    Bãi trống
       │         │
       ▼         ▼
   Mở cổng    Phát tín hiệu
       │       thông báo
       ▼
   Đóng cổng
       │
       ▼
Cập nhật trạng thái bãi xe
```

### 4. Hai chế độ cập nhật ô đỗ

Trong firmware có tùy chọn:

```cpp
#define AUTO_SLOT_SIMULATION true
```

#### Chế độ mô phỏng tự động

```cpp
#define AUTO_SLOT_SIMULATION true
```

Ở chế độ này:

- Khi xe đi vào, chương trình tự đánh dấu một ô trống là có xe.
- Khi xe đi ra, chương trình tự giải phóng một ô đang có xe.
- Phù hợp để mô phỏng nhanh luồng hoạt động trên Wokwi.

#### Chế độ đọc cảm biến ô đỗ

```cpp
#define AUTO_SLOT_SIMULATION false
```

Ở chế độ này:

- ESP32 đọc trực tiếp trạng thái từ các chân cảm biến của 3 ô đỗ.
- Firmware hiện xử lý mức `LOW` là trạng thái có xe.
- Cần kiểm tra lại mức tín hiệu của cảm biến thực tế trước khi sử dụng.

> Trạng thái cảm biến trong mô hình thực tế phụ thuộc vào cách nối dây và loại cảm biến. Cần điều chỉnh chương trình nếu cảm biến hoạt động ngược mức logic.

---

## 📁 Cấu trúc thư mục

Cấu trúc dự án sau khi tích hợp đầy đủ các phần:

```text
smart_parking_esp32_n16/
│
├── include/
│   ├── README
│   └── config.example.h       # Mẫu cấu hình kết nối
│
├── lib/
│   └── README
│
├── src/
│   └── main.cpp               # Chương trình chính ESP32
│
├── node-red/
│   └── flow.json              # Flow Node-RED đã loại thông tin riêng
│
├── test/
│   ├── ...                    # Kịch bản và sơ đồ kiểm thử Wokwi
│   └── middleware-test-results.txt
│                              # Kết quả kiểm thử do nhóm ghi trước đây
│
├── .gitignore                 # Danh sách file không đưa lên Git
├── diagram.json               # Sơ đồ mạch Wokwi
├── platformio.ini             # Cấu hình PlatformIO và thư viện
├── wokwi.toml                 # Cấu hình mô phỏng Wokwi
└── README.md                  # Tài liệu dự án
```

> Tên và cấu trúc thư mục có thể khác nếu các nhánh bổ sung chưa được merge vào nhánh chính.

---

## 🚀 Hướng dẫn cài đặt

### 1. Yêu cầu

Cần chuẩn bị:

- Visual Studio Code.
- Extension PlatformIO IDE.
- Extension Wokwi for VS Code nếu chạy mô phỏng Wokwi.
- Tài khoản Blynk.
- MQTT Broker, ví dụ EMQX Cloud.
- Node.js và Node-RED nếu sử dụng middleware.
- Telegram Bot và Chat ID nếu sử dụng cảnh báo Telegram.

### 2. Tải dự án

```bash
git clone https://github.com/lanthanh2410/smart_parking_esp32_n16.git
```

Di chuyển vào thư mục dự án:

```bash
cd smart_parking_esp32_n16
```

Mở thư mục bằng Visual Studio Code.

### 3. Cài thư viện

PlatformIO sẽ đọc các thư viện trong `platformio.ini` và cài đặt khi build dự án.

Các thư viện bao gồm:

```ini
lib_deps =
    adafruit/Adafruit SSD1306@^2.5.13
    adafruit/Adafruit GFX Library@^1.11.11
    madhephaestus/ESP32Servo@^3.0.6
    knolleary/PubSubClient@^2.8
    bblanchon/ArduinoJson@^7.3.0
    blynkkk/Blynk
```

### 4. Tạo file cấu hình riêng

Sao chép file:

```text
include/config.example.h
```

thành:

```text
include/config.h
```

Sau đó điền thông tin tương ứng:

```cpp
#pragma once

#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Smart Parking System"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""

#define MQTT_SERVER "YOUR_MQTT_HOST"
#define MQTT_PORT 8883
#define MQTT_USER "YOUR_MQTT_USERNAME"
#define MQTT_PASSWORD "YOUR_MQTT_PASSWORD"
```

Ý nghĩa các thông số:

| Cấu hình | Ý nghĩa |
|---|---|
| `BLYNK_TEMPLATE_ID` | ID template trên Blynk |
| `BLYNK_TEMPLATE_NAME` | Tên template Blynk |
| `BLYNK_AUTH_TOKEN` | Auth token của thiết bị Blynk |
| `WIFI_SSID` | Tên mạng Wi-Fi |
| `WIFI_PASSWORD` | Mật khẩu Wi-Fi |
| `MQTT_SERVER` | Địa chỉ MQTT Broker |
| `MQTT_PORT` | Cổng MQTT |
| `MQTT_USER` | Tên đăng nhập MQTT |
| `MQTT_PASSWORD` | Mật khẩu MQTT |

**Không đưa file `include/config.h` lên GitHub** vì file này chứa thông tin đăng nhập.

### 5. Build chương trình

Trong VS Code:

1. Mở PlatformIO.
2. Chọn môi trường `esp32dev`.
3. Chọn **Build**.
4. Kiểm tra kết quả trong Terminal.

Hoặc sử dụng lệnh nếu PlatformIO CLI đã được cài đặt:

```bash
pio run
```

---

## 📱 Cấu hình Blynk

### 1. Tạo Template và Device

Trên Blynk:

1. Tạo một Template cho hệ thống bãi xe.
2. Tạo thiết bị dựa trên Template.
3. Lấy các thông tin:
   - Template ID.
   - Template Name.
   - Device Auth Token.
4. Điền các thông tin vào file `include/config.h`.

### 2. Tạo Datastream

| Virtual Pin | Tên gợi ý | Kiểu dữ liệu | Min | Max | Ý nghĩa |
|---|---|---|---:|---:|---|
| V1 | Available Slots | Integer | 0 | 3 | Số chỗ còn trống |
| V2 | Slot 1 | Integer | 0 | 1 | Trạng thái ô 1 |
| V3 | Slot 2 | Integer | 0 | 1 | Trạng thái ô 2 |
| V4 | Slot 3 | Integer | 0 | 1 | Trạng thái ô 3 |
| V5 | Manual Gate | Integer | 0 | 1 | Điều khiển mở cổng vào |

Quy ước cho V2–V4:

```text
0 = Ô trống
1 = Ô đang có xe
```

### 3. Thiết kế Dashboard

Có thể sử dụng các widget sau:

| Widget | Datastream | Mục đích |
|---|---|---|
| Gauge hoặc Value Display | V1 | Hiển thị số chỗ trống |
| LED | V2 | Trạng thái ô 1 |
| LED | V3 | Trạng thái ô 2 |
| LED | V4 | Trạng thái ô 3 |
| Button | V5 | Mở cổng vào |
| Chart | V1 | Theo dõi số chỗ trống theo thời gian |

### 4. Điều khiển cổng qua V5

Khi V5 nhận giá trị `1`:

1. ESP32 nhận lệnh từ Blynk.
2. Chương trình xử lý mở cổng vào.
3. Sau khi xử lý, firmware gửi giá trị `0` về V5.

Nếu đồng thời sử dụng flow Node-RED có chức năng đọc V5, cần tắt một trong hai đường điều khiển để tránh gửi lệnh trùng.

---

## 📡 Cấu hình MQTT

### 1. Vai trò của MQTT

MQTT được sử dụng để:

- Gửi dữ liệu trạng thái từ ESP32 đến Node-RED.
- Gửi lệnh điều khiển từ Node-RED đến ESP32.
- Tách biệt thiết bị phần cứng và các ứng dụng xử lý dữ liệu.

### 2. Các topic

| Topic | Chiều dữ liệu | Chức năng |
|---|---|---|
| `smartparking/data` | ESP32 → Broker → Node-RED | Truyền dữ liệu bãi xe |
| `smartparking/control` | Node-RED / MQTT client → Broker → ESP32 | Gửi lệnh điều khiển |

### 3. Dữ liệu bãi xe

Ví dụ payload:

```json
{
  "event": "HEARTBEAT",
  "total_slots": 3,
  "available_slots": 1,
  "occupied_slots": 2,
  "slot1": true,
  "slot2": true,
  "slot3": false
}
```

### 4. Ý nghĩa các trường

| Trường | Kiểu | Ý nghĩa |
|---|---|---|
| `event` | String | Loại sự kiện |
| `total_slots` | Integer | Tổng số ô đỗ |
| `available_slots` | Integer | Số ô còn trống |
| `occupied_slots` | Integer | Số ô đang có xe |
| `slot1` | Boolean | Trạng thái ô 1 |
| `slot2` | Boolean | Trạng thái ô 2 |
| `slot3` | Boolean | Trạng thái ô 3 |

Quy ước:

```text
true  = Có xe
false = Trống
```

### 5. Các sự kiện

| Sự kiện | Ý nghĩa |
|---|---|
| `SYSTEM_BOOT` | Hệ thống vừa khởi động |
| `HEARTBEAT` | Bản tin trạng thái định kỳ |
| `SLOT_CHANGED` | Trạng thái ô đỗ thay đổi |
| `GATE_ENTRY_OPEN` | Cổng vào mở |
| `GATE_ENTRY_CLOSED` | Cổng vào đóng |
| `GATE_EXIT_OPEN` | Cổng ra mở |
| `GATE_EXIT_CLOSED` | Cổng ra đóng |
| `GATE_ENTRY_BLOCKED_FULL` | Từ chối mở cổng vào do bãi đầy |
| `GATE_EXIT_BLOCKED_EMPTY` | Không xử lý xe ra do bãi đang trống |

### 6. Lệnh điều khiển

Gửi đến topic:

```text
smartparking/control
```

Mở cổng vào:

```text
OPEN_ENTRY
```

Mở cổng ra:

```text
OPEN_EXIT
```

> Chỉ cấp quyền publish topic điều khiển cho những tài khoản cần sử dụng. Lệnh MQTT có thể làm servo hoạt động.

---

## 🔄 Cấu hình Node-RED

### 1. Vai trò của Node-RED

Node-RED thực hiện các chức năng:

- Nhận dữ liệu từ topic MQTT.
- Xử lý trạng thái bãi xe.
- Gửi cảnh báo Telegram.
- Hỗ trợ cập nhật dữ liệu Blynk.
- Hỗ trợ gửi lệnh mở cổng qua MQTT.
- Hiển thị dữ liệu và kết quả xử lý trong Debug.

### 2. Cài đặt node cần thiết

Flow sử dụng node Telegram:

```text
node-red-contrib-telegrambot
```

Bản flow gốc ghi nhận phiên bản:

```text
19.0.3
```

Có thể cài đặt thông qua **Manage palette** trong giao diện Node-RED.

### 3. Import flow

1. Chạy Node-RED.
2. Mở giao diện quản lý Node-RED trên trình duyệt.
3. Chọn menu ở góc phải.
4. Chọn **Import**.
5. Chọn file:

```text
node-red/flow.json
```

6. Kiểm tra các node sau khi import.
7. Cấu hình lại thông tin MQTT, Telegram và Blynk nếu sử dụng.
8. Chọn **Deploy**.

### 4. Cấu hình MQTT node

Trong MQTT broker configuration:

- Điền địa chỉ broker.
- Điền cổng, ví dụ `8883` khi sử dụng MQTT over TLS.
- Thiết lập tài khoản và mật khẩu MQTT.
- Cấu hình TLS phù hợp với broker.
- Kiểm tra trạng thái kết nối trên node.

Sau khi cấu hình đúng, node MQTT cần hiển thị trạng thái kết nối thành công.

### 5. Các nhánh chính trong flow

#### Nhánh nhận và xử lý dữ liệu

```text
MQTT in: smartparking/data
            │
            ├──► Xử lý dữ liệu Blynk
            │
            └──► Kiểm tra bãi đầy
```

#### Nhánh Telegram

```text
MQTT data
    │
    ▼
Check Parking Full
    │
    ▼
Telegram sender
```

#### Nhánh điều khiển từ Node-RED

```text
Open Entry Gate ──┐
                  ├──► MQTT out: smartparking/control
Open Exit Gate ───┘
```

#### Nhánh cập nhật Blynk

Flow có nhánh tùy chọn gửi dữ liệu lên Blynk:

```text
MQTT data
    │
    ▼
Xử lý uplink
    │
    ▼
Blynk HTTP API
```

Do firmware hiện cũng cập nhật Blynk trực tiếp, hãy chọn một luồng cập nhật phù hợp để tránh dữ liệu bị gửi trùng.

### 6. Biến môi trường Node-RED

Bản flow đã làm sạch sử dụng các biến môi trường:

| Biến | Mục đích |
|---|---|
| `TELEGRAM_CHAT_ID` | Chat ID nhận cảnh báo |
| `BLYNK_TOKEN` | Blynk Auth Token nếu dùng nhánh Blynk của Node-RED |
| `BLYNK_SERVER` | Máy chủ Blynk; mặc định là `blynk.cloud` |

Cần thiết lập các biến trước khi khởi động tiến trình Node-RED.

> Không đưa token thật vào flow JSON hoặc ảnh chụp màn hình khi chia sẻ công khai.

---

## 🤖 Cấu hình Telegram

### 1. Tạo Telegram Bot

1. Mở Telegram.
2. Tìm **BotFather**.
3. Làm theo hướng dẫn để tạo bot mới.
4. Lưu Bot Token vào nơi an toàn.
5. Cấu hình Bot Token trong Telegram bot configuration node của Node-RED.

### 2. Lấy Chat ID

Cần xác định Chat ID của cuộc trò chuyện hoặc nhóm sẽ nhận thông báo, sau đó thiết lập biến:

```text
TELEGRAM_CHAT_ID
```

### 3. Nội dung cảnh báo

Khi bãi xe đầy, hệ thống gửi thông báo tương tự:

```text
🚨 CẢNH BÁO SMART PARKING
Bãi xe hiện tại đã hết chỗ (0/3 trống)!
```

### 4. Điều kiện gửi

```text
available_slots = 0
```

Flow sử dụng trạng thái nội bộ để hạn chế gửi lặp trong cùng một lần bãi đầy.

> Telegram receiver trong flow hiện tại được nối đến node Debug. Không nên hiểu rằng bot đã hỗ trợ điều khiển cổng bằng tin nhắn nếu chưa bổ sung và kiểm thử chức năng đó.

---

## 🧪 Chạy mô phỏng Wokwi

### Bước 1: Mở dự án

Mở thư mục dự án bằng Visual Studio Code.

### Bước 2: Build firmware

Chạy:

```bash
pio run
```

Hoặc sử dụng nút **Build** của PlatformIO.

Sau khi build thành công, PlatformIO tạo firmware trong thư mục build của môi trường `esp32dev`.

### Bước 3: Chạy Wokwi

1. Mở Command Palette trong VS Code:

```text
Ctrl + Shift + P
```

2. Chọn:

```text
Wokwi: Start Simulator
```

3. Quan sát:
   - Mạch mô phỏng.
   - Màn hình OLED.
   - Trạng thái servo.
   - Đèn LED.
   - Serial Monitor.

### Bước 4: Theo dõi Serial Monitor

Tốc độ Serial Monitor:

```text
115200 baud
```

Kiểm tra các thông báo kết nối Wi-Fi, Blynk và MQTT trong Serial Monitor.

### Bước 5: Thử các tình huống

- Cho xe vào khi bãi còn chỗ.
- Cho xe vào đến khi bãi đầy.
- Thử xe vào khi bãi đã đầy.
- Cho xe ra.
- Gửi lệnh mở cổng qua Node-RED.
- Điều khiển cổng vào qua Blynk.
- Kiểm tra thông báo Telegram khi bãi đầy.

---

## ✅ Kiểm thử hệ thống

### 1. Các tình huống cần kiểm tra

| Mã | Nội dung kiểm thử | Kết quả mong đợi |
|---|---|---|
| TC01 | Khởi động hệ thống | ESP32 khởi tạo các thiết bị và kết nối dịch vụ |
| TC02 | Xe vào khi còn chỗ | Cổng vào mở, trạng thái bãi được cập nhật |
| TC03 | Xe vào khi bãi đầy | Hệ thống cảnh báo và không tự mở cổng theo cảm biến |
| TC04 | Xe ra khi bãi có xe | Cổng ra mở và trạng thái bãi cập nhật |
| TC05 | Xe ra khi bãi trống | Hệ thống phát tín hiệu thông báo |
| TC06 | Kiểm tra trạng thái ô đỗ | OLED, LED và dữ liệu trạng thái tương ứng |
| TC07 | Kiểm tra MQTT | Node-RED nhận được dữ liệu từ ESP32 |
| TC08 | Điều khiển cổng từ xa | ESP32 nhận và xử lý lệnh MQTT |
| TC09 | Kiểm tra Blynk | Dashboard nhận dữ liệu và nút V5 hoạt động |
| TC10 | Kiểm tra Telegram | Bot gửi cảnh báo khi bãi đầy |
| TC11 | Kiểm tra chống gửi lặp | Không gửi liên tục khi bãi vẫn đầy |
| TC12 | Kiểm tra kết nối lại | Các thành phần kết nối lại sau khi khởi động lại hoặc mất kết nối |

### 2. Kết quả kiểm thử đã lưu

Thư mục `test/` có thể bao gồm:

- Kịch bản kiểm thử Wokwi.
- Các sơ đồ phục vụ từng tình huống.
- Kết quả kiểm thử middleware được nhóm ghi nhận trước đây.

File:

```text
test/middleware-test-results.txt
```

là kết quả đã được ghi lại trong quá trình thực hiện đồ án. Cần chạy lại khi thay đổi firmware, flow hoặc thông tin dịch vụ.

> Các kết quả được lưu trước đây không đồng nghĩa với việc phiên bản hiện tại đã được kiểm thử lại trên mọi môi trường.

---

## 🔐 Các vấn đề cần lưu ý

### 1. Bảo vệ thông tin đăng nhập

Không đưa các thông tin sau lên repository công khai:

- Blynk Auth Token.
- MQTT Username và Password.
- Telegram Bot Token.
- Chat ID cá nhân nếu không cần chia sẻ.
- Mật khẩu Wi-Fi.
- URL API có chứa token.

Sử dụng file cấu hình riêng và biến môi trường.

### 2. Thông tin từng được đưa lên Git

Nếu token hoặc mật khẩu đã từng được commit công khai:

1. Thu hồi hoặc đổi thông tin đó trên dịch vụ tương ứng.
2. Cập nhật thông tin mới trong cấu hình riêng.
3. Kiểm tra lịch sử commit và các bản sao đã chia sẻ.

Chỉ xóa token khỏi phiên bản hiện tại của source **không tự xóa token khỏi lịch sử Git**.

### 3. Xác thực chứng chỉ MQTT

Firmware hiện tại sử dụng:

```cpp
espClient.setInsecure();
```

Điều này có nghĩa là kết nối TLS không xác thực chứng chỉ máy chủ theo cách thông thường. Cần cấu hình chứng chỉ CA đáng tin cậy và kiểm thử lại trước khi triển khai thực tế.

### 4. Kết nối mạng

Chương trình hiện có các vòng chờ kết nối Wi-Fi và MQTT. Khi mạng hoặc broker không khả dụng, hệ thống có thể bị giữ trong quá trình kết nối lại.

### 5. Nguồn điện và servo

Khi sử dụng phần cứng thật:

- Kiểm tra nguồn cấp cho servo.
- Kiểm tra dòng tiêu thụ.
- Kiểm tra các chân tín hiệu.
- Đảm bảo các thiết bị có chung GND theo thiết kế mạch.
- Không giả định rằng cấu hình nguồn trong Wokwi phù hợp hoàn toàn với mô hình vật lý.

---

## 🔮 Hướng phát triển

Trong tương lai, hệ thống có thể được mở rộng theo các hướng sau:

- Tăng số lượng ô đỗ.
- Bổ sung cảm biến thực tế cho từng vị trí.
- Lưu lịch sử xe ra vào.
- Thống kê thời gian và tần suất sử dụng bãi xe.
- Phân quyền người quản lý và người sử dụng.
- Xây dựng giao diện web quản lý.
- Bổ sung camera hoặc nhận diện biển số.
- Tích hợp đặt chỗ trước.
- Tính phí dựa trên thời gian đỗ.
- Cải thiện xử lý khi mất mạng.
- Xác thực chứng chỉ TLS và tăng cường bảo mật MQTT.
- Hoàn thiện kiểm thử trên mô hình vật lý.
