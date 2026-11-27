# Thiết Kế Kỹ Thuật: Veyon Custom (NetSupport School Edition)

Tài liệu này mô tả kiến trúc, thiết kế chi tiết từng tính năng, giao thức truyền thông và lộ trình triển khai bản tùy biến từ mã nguồn mở **Veyon** (giấy phép `GPL-2.0-or-later`), phục vụ quản lý phòng máy tính nội bộ tương tự **NetSupport School**.

---

## 1. Mục Tiêu & Phạm Vi

### 1.1. Danh sách tính năng yêu cầu
| # | Tính năng | Phạm vi tác động | Mức độ ưu tiên |
|---|-----------|------------------|----------------|
| 1 | **Gộp hệ thống nút nguồn** thành 1 menu duy nhất | Chỉ Veyon Master | P1 (Nhanh) |
| 2 | **Menu Khởi chạy nhanh (Quick Launch)** thay thế `Run Program` & `Run Web`, cấu hình và lưu trực tiếp trên Master không cần vào Configurator | Chỉ Veyon Master | P1 (Nhanh) |
| 3 | **Quản lý mạng (Chặn Internet / LAN)** | Master + Client (`VeyonService`) | P2 (Trung bình) |
| 4 | **Cài phần mềm từ xa (Remote Install)** | Master + Client (`VeyonService`) | P3 (Nâng cao) |
| 5 | **Gỡ phần mềm từ xa (Remote Uninstall)** | Master + Client (`VeyonService`) | P3 (Nâng cao) |

### 1.2. Môi trường mục tiêu
* **Hệ điều hành:** Windows 10 / Windows 11 (x64) cho cả máy giáo viên (Master) và máy học sinh (Client).
* **Nền tảng mã nguồn:** Veyon 4.9.x+ (C++17 / Qt / CMake).
* **Triển khai:** Cài đặt bản build custom lên cả máy Master và máy Client (để `VeyonService` trên Client có quyền `SYSTEM` thực thi các tác vụ Firewall và cài/gỡ phần mềm không bị vướng UAC).

### 1.3. Chiến lược Git & Quản lý mã nguồn
* Lưu trữ tại **repo private**.
* Giữ nguyên lịch sử và nhánh `upstream` trỏ về `https://github.com/veyon/veyon.git` để dễ dàng kéo các bản vá bảo mật.
* **Nguyên tắc vàng:** Hạn chế tối đa sửa vào `core/` và `master/`. Ưu tiên viết **Plugin mới** trong thư mục `plugins/` để tránh xung đột mã nguồn (merge conflict) khi nâng cấp phiên bản Veyon.

---

## 2. Kiến Trúc Tổng Thể Trên Nền Veyon

Veyon sử dụng kiến trúc plugin xoay quanh `FeaturePluginInterface`, giao tiếp giữa Master và Client thông qua kênh mã hóa sẵn có bằng `FeatureMessage`.

```mermaid
flowchart LR
    subgraph Master["Máy Giáo Viên (Veyon Master - User Mode)"]
        UI["Toolbar & Dialogs (Qt Widgets)"]
        MPlugin["Feature Plugins (Master Side)"]
        QLStore["quicklaunch.json (%APPDATA%)"]
        UI <--> MPlugin
        MPlugin <--> QLStore
    end

    subgraph Network["Kênh Veyon Có Sẵn (TLS + Auth)"]
        Msg["FeatureMessage (Command + Arguments)"]
    end

    subgraph Client["Máy Học Sinh (Veyon Client)"]
        Svc["VeyonService / VeyonServer (Quyền SYSTEM)"]
        CPlugin["Feature Plugins (Server Side)"]
        FW["Windows Firewall API (INetFwPolicy2)"]
        Inst["QProcess (msiexec / installer / uninstall)"]
        Reg["Windows Registry (Uninstall Keys)"]
        Worker["VeyonWorker (User Session - Mở App/Web)"]

        Svc <--> CPlugin
        CPlugin --> FW
        CPlugin --> Inst
        CPlugin --> Reg
        Svc --> Worker
    end

    MPlugin <--> Msg <--> Svc
```

### Cấu trúc thư mục dự kiến trong repo Veyon
```text
veyon/
├── plugins/
│   ├── powercontrol/          # [Sửa nhẹ] Gom các nút nguồn thành 1 menu cha duy nhất
│   ├── desktopservices/       # [Giữ nguyên] Tái sử dụng backend RunProgram / OpenWebsite
│   ├── quicklaunch/           # [Mới - Master only] Menu Run Program & Web tùy biến + JSON store
│   ├── internetcontrol/       # [Mới - Master + Client] Chặn/mở mạng qua Windows Firewall API
│   └── softwaremanagement/    # [Mới - Master + Client] Cài đặt & gỡ cài đặt phần mềm từ xa
└── master/src/
    └── MainWindow.cpp         # [Sửa rất nhẹ nếu cần] Ẩn/sắp xếp nút toolbar mặc định
```

---

## 3. Thiết Kế Chi Tiết Từng Tính Năng

---

### Tính năng 1: Gộp Hệ Thống Nút Nguồn Thành 1 Menu Duy Nhất

#### Yêu cầu
Thay vì hiển thị nhiều nút rời rạc (`Power On`, `Reboot`, `Power Down`, `Log Off`...) chiếm diện tích thanh công cụ, gom toàn bộ vào **1 nút duy nhất: "Nguồn (Power)"** dạng menu thả xuống (dropdown).

#### Thiết kế kỹ thuật (`plugins/powercontrol/`)
1. **Khai báo Feature cha:**
   * Thêm 1 feature gốc `m_powerMenuFeature` với:
     * `Feature::Flags`: `Feature::Flag::Master | Feature::Flag::Option` (hoặc cấu hình làm nút cha chứa sub-features).
     * Tên hiển thị: `Power` / `Nguồn`.
     * Icon: biểu tượng nút nguồn chuẩn.
2. **Gắn các Feature con vào Feature cha:**
   * Gán `parentUid = m_powerMenuFeature.uid()` cho các tính năng sẵn có:
     * `Power On` (Wake-on-LAN)
     * `Reboot` (Khởi động lại)
     * `Power Down` (Tắt máy)
     * `Power Down (Now)` / `Install Updates and Power Down` (nếu cần)
   * *(Tùy chọn)* Gắn thêm `UserLogoff` (từ `usersessioncontrol`) hoặc giữ riêng nhóm phiên đăng nhập tùy nhu cầu giáo viên.
3. **An toàn thao tác (UX):**
   * Bật hộp thoại xác nhận mặc định cho các thao tác nguy hiểm (`Reboot`, `Power Down`) hiển thị rõ số lượng máy đang được chọn (ví dụ: *"Bạn có chắc muốn tắt 32 máy tính đang chọn?"*).
4. **Ảnh hưởng Client:** **Không cần sửa Client.** Toàn bộ UID của các feature con giữ nguyên để tương thích 100% với `PowerControlFeaturePlugin` trên Client.

---

### Tính năng 2: Menu "Quick Launch" (Run Program & Run Web) Tùy Biến Trực Tiếp Trên Master

#### Yêu cầu
* Thay thế hai nút tách biệt `Run Program` và `Run Web` bằng 1 menu thả xuống (hoặc 2 nhóm rõ ràng trong 1 menu).
* Giáo viên có thể **thêm / sửa / xóa / lưu lại** danh sách phần mềm và trang web ngay trên Veyon Master mà **không cần quyền Admin** và **không cần mở `veyon-configurator`**.

#### Thiết kế kỹ thuật (`plugins/quicklaunch/`)
1. **Lưu trữ cục bộ (User-level Storage):**
   * Đường dẫn file: `QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/quicklaunch.json"` (trên Windows là `%APPDATA%\Veyon\quicklaunch.json`).
   * **Schema JSON:**
     ```json
     {
       "version": 1,
       "programs": [
         {
           "id": "uuid-1",
           "name": "Word",
           "path": "C:\\Program Files\\Microsoft Office\\root\\Office16\\WINWORD.EXE",
           "arguments": ""
         },
         {
           "id": "uuid-2",
           "name": "Scratch 3",
           "path": "C:\\Program Files (x86)\\Scratch 3\\Scratch 3.exe",
           "arguments": ""
         }
       ],
       "websites": [
         {
           "id": "uuid-3",
           "name": "LMS Trường học",
           "url": "https://lms.school.edu.vn"
         },
         {
           "id": "uuid-4",
           "name": "TypingClub",
           "url": "https://www.typingclub.com"
         }
       ]
     }
     ```
2. **Giao diện trên Master:**
   * **Nút Toolbar:** `Khởi chạy nhanh` (icon launcher) dạng dropdown gồm:
     * Nhóm **Ứng dụng** (danh sách từ `programs[]`) + mục `Chạy ứng dụng khác...` (nhập nhanh 1 lần, có checkbox *"Lưu vào danh sách"*).
     * Dấu phân cách (`Separator`).
     * Nhóm **Trang web** (danh sách từ `websites[]`) + mục `Mở trang web khác...` (nhập nhanh 1 lần, có checkbox *"Lưu vào danh sách"*).
     * Dấu phân cách (`Separator`).
     * Mục **`Quản lý danh sách...`** -> Mở `QuickLaunchManagerDialog`.
   * **`QuickLaunchManagerDialog`:**
     * Gồm 2 tab: **Ứng dụng** và **Trang web**.
     * Các nút: `Thêm`, `Sửa`, `Xóa`, `Lên / Xuống` (sắp xếp thứ tự), `Xuất file (.json)`, `Nhập file (.json)` (tiện chia sẻ cấu hình giữa các máy giáo viên).
     * Lưu ngay vào `quicklaunch.json` khi bấm `Lưu` và tự động cập nhật lại menu trên toolbar (không cần khởi động lại Veyon Master).
3. **Thực thi lệnh xuống Client:**
   * Không cần viết code mới phía Client.
   * Khi giáo viên bấm một mục trong `programs[]`, Master gửi `FeatureMessage` tới `DesktopServicesFeaturePlugin` (`RunProgram` feature UID) có sẵn của Veyon.
   * Khi bấm một mục trong `websites[]`, Master gửi `FeatureMessage` tới `OpenWebsite` feature UID có sẵn.
4. **Ẩn nút cũ:**
   * Cấu hình mặc định ẩn 2 nút `RunProgram` và `OpenWebsite` khỏi toolbar (hoặc cho phép bật lại trong cấu hình nếu muốn).

---

### Tính năng 3: Quản Lý Mạng — Chặn Internet (`plugins/internetcontrol/`)

#### Yêu cầu
Giáo viên có thể bật/tắt chặn truy cập Internet cho từng máy hoặc cả phòng máy chỉ bằng 1 nút bấm, tương tự tính năng *Internet Control* của NetSupport School, nhưng **tuyệt đối không làm mất kết nối giữa Veyon Master và Client**.

#### Thiết kế kỹ thuật
1. **Chế độ hoạt động (Giai đoạn 1 — Core):**
   * `Unblocked`: Cho phép mạng bình thường (gỡ toàn bộ rule do plugin tạo).
   * `BlockInternet`: Chặn toàn bộ lưu lượng ra Internet (TCP/UDP Outbound), **chỉ cho phép mạng nội bộ (LAN)** và kết nối Veyon.
   * *(Giai đoạn 2 — Mở rộng)* `Whitelist` / `Blacklist`: Chặn/cho phép theo danh sách tên miền (quản lý block riêng trong file `C:\Windows\System32\drivers\etc\hosts` có đánh dấu `# BEGIN VEYON_BLOCK` ... `# END VEYON_BLOCK` hoặc local DNS filter).

2. **Giao thức `FeatureMessage`:**
   * `Command::BlockInternet` -> Args: `{ allowLan: bool, masterIp: QString }`
   * `Command::UnblockInternet` -> Args: `{}`
   * `Command::QueryStatus` -> Trả về `{ blocked: bool, mode: int }` để Master đồng bộ trạng thái icon.

3. **Cơ chế thực thi phía Client (Windows — `VeyonService` chạy quyền `SYSTEM`):**
   * Sử dụng **Windows Firewall with Advanced Security COM API (`INetFwPolicy2`, `INetFwRules`, `INetFwRule`)** thay vì gọi lệnh `netsh` liên tục.
   * Toàn bộ rule do plugin tạo ra đều gắn chung `Grouping = "VeyonInternetControl"` để dễ quản lý và xóa sạch chỉ trong 1 vòng lặp.
   * **Cơ chế chống tự khóa (Anti-Lockout Safeguards — BẮT BUỘC):**
     Trước khi bật rule chặn Outbound, luôn đảm bảo tồn tại các rule `Allow` cho:
     1. Tiến trình `veyon-server.exe` và `veyon-service.exe`.
     2. Các cổng Veyon (`11100`, `11200`, `11300`) TCP In/Out.
     3. IP của máy Master gửi lệnh (và dải LocalSubnet nếu bật `allowLan = true`).
     4. Loopback (`127.0.0.1`, `::1`).
   * **Cơ chế Failsafe (Tránh học sinh bị khóa mạng vĩnh viễn):**
     * Nếu `VeyonService` tắt bình thường (shutdown/restart máy), tự động dọn dẹp rule `"VeyonInternetControl"` (có thể tùy chọn bật/tắt hành vi này).
     * Khi máy học sinh khởi động lại, trạng thái mạng mặc định trở về bình thường cho tới khi Master kết nối và áp dụng lại chính sách.

4. **Giao diện trên Master:**
   * Nút Toggle trên toolbar: **Chặn mạng** (đổi màu/trạng thái khi đang kích hoạt).
   * Hiển thị **icon/badge nhỏ** (vd: quả cầu có dấu gạch chéo đỏ) trên góc thumbnail của những máy học sinh đang bị chặn mạng.

---

### Tính năng 4: Cài Phần Mềm Từ Xa (`plugins/softwaremanagement/` — Install)

#### Yêu cầu
Giáo viên chọn 1 hoặc nhiều máy học sinh, chọn bộ cài phần mềm và cài đặt âm thầm (silent install) không hiện hộp thoại UAC hay Next-Next trên máy học sinh, đồng thời theo dõi được tiến độ cài đặt trên Master.

#### Thiết kế kỹ thuật
1. **Nguồn bộ cài hỗ trợ:**
   * **Chế độ 1 — File từ máy giáo viên (`.msi`, `.exe`):** Master chia nhỏ file thành từng chunk (vd: 256 KB – 1 MB), gửi qua `FeatureMessage` (tương tự cơ chế `FileTransferFeaturePlugin` của Veyon) kèm mã băm `SHA-256` để kiểm tra toàn vẹn. Client lưu vào thư mục tạm `%ProgramData%\Veyon\Staging\<jobId>\`.
   * **Chế độ 2 — Đường dẫn mạng nội bộ (UNC `\\Server\Share\setup.msi` hoặc HTTP nội bộ):** Khuyên dùng khi cài bộ cài nặng (Office, Visual Studio...) cho 30–50 máy cùng lúc để tránh nghẽn mạng máy giáo viên.
   * **Chế độ 3 — `winget` (Tùy chọn):** Gửi Package ID (vd: `Google.Chrome`) để Client tự chạy `winget install --id <id> --silent --accept-package-agreements --accept-source-agreements`.

2. **Tự động gợi ý tham số Silent Install:**
   * `.msi`: `msiexec.exe /i "<path>" /qn /norestart`
   * `.exe`: Cho giáo viên chọn preset phổ biến (`/S` cho NSIS, `/VERYSILENT /NORESTART` cho Inno Setup, `/quiet /norestart` cho Burn/WiX) hoặc nhập tùy chỉnh. Cho phép lưu lại cấu hình cài đặt hay dùng vào file JSON.

3. **Thực thi phía Client (`VeyonService` — Quyền `SYSTEM`):**
   * Chạy trong **worker thread riêng (`QThread` / `QtConcurrent`)** để không làm treo `VeyonService` và không ngắt kết nối màn hình.
   * Luôn dùng `QProcess::start(program, QStringList args)` (không nối chuỗi `cmd /c`) để chống lỗi đường dẫn có dấu cách và chống Command Injection.
   * Timeout mặc định: 15 phút (có thể chỉnh).
   * Khi kết thúc: Xóa file tạm trong `%ProgramData%\Veyon\Staging\<jobId>\`, gửi về Master: `{ jobId, status, exitCode, message }`.
     * Lưu ý: Với `msiexec`, mã `0` và `3010` (thành công, cần khởi động lại) đều được tính là **Thành công**.

4. **Giao diện trên Master (`RemoteInstallDialog`):**
   * Phần trên: Chọn nguồn file (File máy này / Đường dẫn mạng / Winget), tham số Silent, nút **Bắt đầu cài đặt**.
   * Phần dưới: Bảng theo dõi từng máy gồm các cột: `Tên máy` | `IP` | `Trạng thái` (`Đang gửi file 65%`, `Đang cài đặt...`, `Thành công`, `Lỗi (1603)`) | `Chi tiết log`.

---

### Tính năng 5: Gỡ Phần Mềm Từ Xa (`plugins/softwaremanagement/` — Uninstall)

#### Yêu cầu
Giáo viên xem được danh sách phần mềm đang cài trên máy học sinh (1 máy hoặc tổng hợp nhiều máy) và gỡ cài đặt âm thầm từ xa.

#### Thiết kế kỹ thuật
1. **Thu thập danh sách phần mềm phía Client (`VeyonService`):**
   * Quét Registry Windows:
     * `HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall`
     * `HKLM\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall`
   * Lọc bỏ các mục hệ thống không phải phần mềm người dùng:
     * Bỏ qua mục không có `DisplayName`.
     * Bỏ qua mục có `SystemComponent == 1` hoặc có `ParentKeyName` (thường là bản vá nhỏ/KB).
   * Dữ liệu trả về cho mỗi phần mềm:
     ```json
     {
       "name": "7-Zip 24.08 (x64)",
       "version": "24.08",
       "publisher": "Igor Pavlov",
       "isMsi": true,
       "productCode": "{23170F69-40C1-2702-2408-000001000000}",
       "quietUninstallString": "",
       "uninstallString": "MsiExec.exe /I{23170F69-40C1-2702-2408-000001000000}"
     }
     ```
2. **Giao diện trên Master (`RemoteUninstallDialog`):**
   * Ô tìm kiếm nhanh theo tên phần mềm / nhà phát hành.
   * Nếu chọn **1 máy**: Hiển thị danh sách đầy đủ phần mềm của máy đó.
   * Nếu chọn **nhiều máy**: Gom nhóm theo `name + version`, hiển thị thêm cột `Số máy đang cài` (vd: `18 / 30 máy`). Khi bấm gỡ, chỉ gửi lệnh tới những máy thực sự có cài phần mềm đó.
   * Hộp thoại xác nhận trước khi gỡ + cho phép tùy chỉnh cờ silent nếu phần mềm là `.exe` không có `QuietUninstallString`.
3. **Thực thi gỡ phía Client (`VeyonService` — Quyền `SYSTEM`):**
   * **Ưu tiên 1 (MSI):** Nếu `isMsi == true` (hoặc có `{GUID}` hợp lệ), chạy `msiexec.exe /x {GUID} /qn /norestart`.
   * **Ưu tiên 2:** Nếu có `QuietUninstallString`, tách command & args rồi thực thi.
   * **Ưu tiên 3:** Dùng `UninstallString` kết hợp tham số silent do giáo viên chỉ định (vd: `/S`, `/VERYSILENT`).
   * Trả kết quả (`exitCode`, `status`) về bảng theo dõi trên Master.

---

## 4. Bảo Mật & An Toàn Vận Hành

1. **Xác thực & Mã hóa:** Tái sử dụng 100% lớp xác thực (Keyfile Authentication / Logon Authentication) và mã hóa của Veyon Core. Không mở thêm cổng mạng mới.
2. **Kiểm soát quyền:** Các tính năng `internetcontrol` và `softwaremanagement` chỉ chấp nhận lệnh từ Master đã xác thực hợp lệ.
3. **Audit Logging:** Ghi log rõ ràng trên Client (`VeyonService` log) mỗi khi thực thi: thời gian, IP máy Master, loại hành động (chặn mạng / cài đặt / gỡ cài đặt), tên gói và mã kết quả.
4. **Phòng chống Command Injection:** Không truyền chuỗi lệnh thô vào `cmd.exe /c` hay PowerShell `-Command` với input từ người dùng; luôn dùng `QProcess::start(exe, argList)` và kiểm tra tính hợp lệ của `ProductCode` (regex UUID cho MSI).

---

## 5. Môi Trường Build & Lộ Trình Triển Khai

### 5.1. Môi trường Build Windows Installer (`.exe`)
Khuyến nghị dùng **Docker image cross-compile chính thức của Veyon** (trên Windows qua Docker Desktop / WSL2) để build ra bộ cài `.exe` đầy đủ (bao gồm Master, Service, Configurator và toàn bộ plugin):
* Ưu điểm: Có sẵn MinGW-w64, Qt, OpenSSL, NSIS để đóng gói trực tiếp file `veyon-x.x.x-win64-setup.exe`, tránh lỗi thiếu thư viện khi build tay trên Windows.
* Khi phát triển và debug nhanh giao diện Master, có thể thiết lập thêm môi trường build native bằng **MSYS2 (MinGW64) + Qt + CMake**.

### 5.2. Lộ trình thực hiện (Roadmap)
* **Phase 0 — Thiết lập nền tảng:**
  * Clone `veyon/veyon` về repo private, tạo nhánh phát triển.
  * Build thành công bản Veyon nguyên bản ra bộ cài Windows `.exe` để xác nhận pipeline build ổn định.
* **Phase 1 — Tính năng Master-only (Ra kết quả nhanh):**
  * Gộp nút nguồn trong `plugins/powercontrol`.
  * Xây dựng plugin `plugins/quicklaunch` (JSON store + `QuickLaunchManagerDialog`).
* **Phase 2 — Quản lý mạng (`plugins/internetcontrol`):**
  * Viết module Windows Firewall API + cơ chế Anti-Lockout + Failsafe.
  * Thêm nút điều khiển và badge trạng thái trên Master.
  * Test kỹ kịch bản mất điện / restart / mất kết nối Master.
* **Phase 3 — Quản lý phần mềm (`plugins/softwaremanagement`):**
  * Làm phần **Gỡ phần mềm từ xa** trước (quét Registry + giao diện bảng + gỡ MSI/Quiet).
  * Làm phần **Cài phần mềm từ xa** (truyền file chunked + UNC share + silent install + bảng tiến độ).
* **Phase 4 — Kiểm thử phòng lab & Đóng gói:**
  * Test trên 1 máy Master + 2–3 máy ảo/máy thật Client (Windows 10 & 11).
  * Đóng gói file cài đặt `.exe` nội bộ và viết hướng dẫn triển khai.
