# Hướng Dẫn Sử Dụng Veyon Custom (Bản Tiếng Việt — Tương Tự NetSupport School)

Tài liệu này hướng dẫn cài đặt, cấu hình và sử dụng toàn bộ các tính năng trên bản **Veyon Custom** (đã Việt hóa giao diện Master & Configurator và tích hợp sẵn toàn bộ plugin mở rộng).

---

## 1. Thành Phần Trong Thư Mục `dist/`

Thư mục `dist/` đã tích hợp sẵn đầy đủ chương trình, thư viện DLL, gói ngôn ngữ Tiếng Việt (`translations/veyon_vi.qm`) và tất cả plugin:

* **`veyon-master.exe`**: Phần mềm dành cho **máy giáo viên** (quản lý, giám sát, điều khiển phòng máy).
* **`veyon-configurator.exe`**: Trình cấu hình hệ thống (thiết lập khóa xác thực, phòng máy, danh sách máy tính, dịch vụ).
* **`veyon-service.exe` / `veyon-server.exe` / `veyon-worker.exe`**: Dịch vụ chạy nền trên **máy học sinh** (quyền `SYSTEM`).
* **`veyon-cli.exe`**: Công cụ dòng lệnh hỗ trợ tự động hóa / triển khai hàng loạt.
* **`plugins/`**: Đã tích hợp sẵn các plugin chuẩn + 4 plugin tùy biến:
  * `powercontrol.dll` (Gộp menu Nguồn)
  * `desktopservices.dll` (Menu Khởi chạy nhanh tùy biến)
  * `internetcontrol.dll` (Chặn toàn bộ Internet & Chặn trang web cụ thể)
  * `softwaremanagement.dll` (Cài & Gỡ phần mềm từ xa)

> **Ngôn ngữ mặc định:** Cả **Veyon Master** và **Veyon Configurator** tự động mở bằng **Tiếng Việt**. Nếu muốn đổi sang ngôn ngữ khác, mở `veyon-configurator.exe` -> **Cấu hình chung** -> **Ngôn ngữ**.

---

## 2. Hướng Dẫn Triển Khai Phòng Máy (Master & Client)

> **Lưu ý quan trọng:** Các tính năng **Quản lý mạng (chặn Internet / chặn web)**, **Cài phần mềm từ xa** và **Gỡ phần mềm từ xa** yêu cầu **cả máy giáo viên và máy học sinh** đều chạy cùng phiên bản **Veyon Custom** này (để `veyon-service.exe` có quyền `SYSTEM` thực thi không bị vướng UAC).

### Bước 1: Cài đặt trên máy Giáo viên (Master)
1. Copy toàn bộ thư mục `dist/` vào máy giáo viên (ví dụ `C:\Program Files\VeyonCustom\`).
2. Chạy **`veyon-configurator.exe`** bằng quyền **Administrator** (chuột phải -> *Run as administrator*):
   * Mục **Cấu hình chung** -> **Xác thực** -> chọn **Xác thực bằng tệp khóa (Key file)**.
   * Mục **Khóa xác thực** -> bấm **Tạo cặp khóa mới** (đặt tên ví dụ `phongmay`).
   * Chọn khóa **Công khai (Public)** -> bấm **Xuất khóa** ra file (ví dụ `phongmay_public_key.pem`) để mang sang máy học sinh.
   * Mục **Phòng máy & Máy tính**:
     * Thêm **Phòng máy** (ví dụ `Phòng Tin Học 1`).
     * Thêm danh sách **Máy tính** (nhập Tên hiển thị, Địa chỉ IP/Tên máy, và Địa chỉ MAC nếu muốn bật máy từ xa qua WOL).
   * Bấm **Áp dụng** để lưu.

### Bước 2: Cài đặt trên máy Học sinh (Client)
1. Copy toàn bộ thư mục `dist/` vào máy học sinh (ví dụ `C:\Program Files\VeyonCustom\`).
2. Mở Command Prompt (**Run as administrator**) tại thư mục đó và chạy:
   ```cmd
   veyon-cli.exe service register
   veyon-cli.exe service start
   ```
3. Mở **`veyon-configurator.exe`** (quyền Administrator):
   * Mục **Cấu hình chung** -> chọn phương thức **Xác thực bằng tệp khóa (Key file)**.
   * Mục **Khóa xác thực** -> bấm **Nhập khóa** -> chọn file `phongmay_public_key.pem` đã xuất từ máy giáo viên.
   * Bấm **Áp dụng** (dịch vụ sẽ tự khởi động lại).

*(Mẹo: Có thể xuất file cấu hình từ 1 máy học sinh bằng **Tệp -> Lưu cấu hình ra tệp**, sau đó nhập nhanh vào các máy học sinh còn lại bằng lệnh `veyon-cli.exe config import config.json`.)*

---

## 3. Hướng Dẫn Sử Dụng Các Tính Năng Mới Trên Veyon Master

Mở **`veyon-master.exe`** trên máy giáo viên. Chọn phòng máy ở bảng bên trái, chọn 1 máy / nhiều máy (hoặc không chọn máy nào để áp dụng cho **cả phòng**).

### 3.1. Menu Nguồn (`Nguồn`)
Toàn bộ thao tác nguồn được gộp gọn trong **1 nút duy nhất** trên thanh công cụ:
* **Bật máy (WOL):** Gửi gói tin Wake-on-LAN bật các máy đang tắt (cần khai báo MAC trong Configurator và bật WOL trong BIOS).
* **Khởi động lại:** Khởi động lại các máy đang chọn (có hộp thoại xác nhận).
* **Tắt máy ngay:** Tắt ngay các máy đang chọn.
* **Cài cập nhật và tắt máy:** Cài Windows Update (nếu có) rồi tắt máy.
* **Tắt máy sau khi học sinh xác nhận:** Hiện thông báo hỏi học sinh trước khi tắt.
* **Hẹn giờ tắt máy:** Hiện đồng hồ đếm ngược trên máy học sinh để kịp lưu bài trước khi tắt.

---

### 3.2. Menu Khởi Chạy Nhanh (`Khởi chạy nhanh`)
Thay thế hoàn toàn 2 nút rời rạc *Run Program* và *Run Web* cũ. **Giáo viên tự thêm/sửa/xóa và lưu trực tiếp mà không cần mở Configurator:**
* **Mở nhanh ứng dụng / trang web đã lưu:** Bấm trực tiếp vào tên ứng dụng (Word, Scratch, Paint...) hoặc trang web (LMS, TypingClub...) trong menu thả xuống để mở đồng loạt trên máy học sinh.
* **Chạy ứng dụng tùy chỉnh... / Mở trang web tùy chỉnh...:** Chạy nhanh 1 lần (có tùy chọn tích *"Lưu lại"* để dùng cho các tiết sau).
* **Quản lý danh sách khởi chạy...:** Mở hộp thoại quản lý gồm 2 tab (**Ứng dụng** và **Trang web**):
  * Hỗ trợ **Thêm**, **Sửa**, **Xóa**, **Di chuyển lên / xuống**.
  * Hỗ trợ **Xuất file JSON** / **Nhập file JSON** để chia sẻ bộ menu giữa các máy giáo viên khác nhau.
  * Bấm **Lưu** -> Menu trên thanh công cụ tự cập nhật ngay lập tức.

---

### 3.3. Quản Lý Mạng — Chặn Internet & Chặn Web Cụ Thể (`Quản lý mạng`)
Bấm nút **Quản lý mạng** trên thanh công cụ để chọn 1 trong 4 chế độ:

1. **Chặn toàn bộ Internet (giữ mạng LAN):**
   * Chặn toàn bộ truy cập ra Internet công cộng (IPv4 & IPv6) bằng Windows Firewall API.
   * **An toàn tuyệt đối:** Tự động loại trừ mạng LAN (`10.x`, `172.16-31.x`, `192.168.x`), máy giáo viên và kết nối Veyon nên **không bao giờ tự cắt mất kết nối quản lý**.
   * **Tự phục hồi (Failsafe):** Khi máy học sinh khởi động lại hoặc dịch vụ Veyon dừng, mạng tự động mở lại bình thường.
2. **Mở lại Internet:** Gỡ bỏ ngay chế độ chặn toàn bộ Internet.
3. **Chặn trang web cụ thể...:**
   * Mở hộp thoại **Chặn trang web cụ thể** (có sẵn danh sách gợi ý như `facebook.com`, `youtube.com`, `tiktok.com`...).
   * Nhập tên miền mới (vd: `gamevui.vn`, `poki.com`) -> bấm **Thêm**. Danh sách tự động lưu lại trên máy giáo viên.
   * Tích chọn các trang muốn chặn -> bấm **Áp dụng chặn web**.
   * Hệ thống tự cập nhật phân vùng riêng trong file `hosts` của máy học sinh (cả tên miền gốc lẫn `www.`) và xóa bộ nhớ đệm DNS (`Flush DNS`) để có hiệu lực ngay lập tức.
4. **Gỡ chặn trang web:** Gỡ bỏ toàn bộ danh sách chặn trang web trên các máy đang chọn.

---

### 3.4. Cài Phần Mềm Từ Xa (`Phần mềm` -> `Cài phần mềm từ xa...`)
Cài đặt phần mềm âm thầm (silent) dưới quyền `SYSTEM`, **không hiện hộp thoại UAC hay bấm Next trên máy học sinh**:
1. Chọn các máy học sinh cần cài -> bấm **Phần mềm** -> **Cài phần mềm từ xa...**
2. Chọn 1 trong 3 nguồn cài đặt:
   * **Tệp cài đặt trên máy này (`.msi` / `.exe`):** Master tự động chia nhỏ tệp (chunk 256 KB), gửi kèm mã kiểm tra **SHA-256** xuống máy học sinh, cài im lặng và tự dọn file tạm sau khi xong.
   * **Đường dẫn mạng chia sẻ (`\\Server\Share\app.msi`):** *Khuyên dùng cho bộ cài nặng* (Office, Visual Studio...) để cài đồng loạt 30–50 máy mà không nghẽn mạng máy giáo viên.
   * **Mã gói Winget (Package ID):** Ví dụ `Google.Chrome`, `7zip.7zip`, `Notepad++.Notepad++`.
3. Chọn **Mẫu tham số cài im lặng** phù hợp (`.msi` mặc định `/qn /norestart`; Inno Setup dùng `/VERYSILENT /NORESTART`; NSIS dùng `/S`) hoặc nhập tham số riêng.
4. Bấm **Bắt đầu cài đặt** và theo dõi trực tiếp cột **Trạng thái** (`Đang gửi tệp...` -> `Đang cài đặt...` -> `Đã cài đặt` / `Lỗi (mã)`).

---

### 3.5. Gỡ Phần Mềm Từ Xa (`Phần mềm` -> `Gỡ phần mềm từ xa...`)
1. Chọn 1 hoặc nhiều máy học sinh -> bấm **Phần mềm** -> **Gỡ phần mềm từ xa...**
2. Hộp thoại tự động quét danh sách phần mềm đã cài trên các máy đang chọn (quét cả Registry 64-bit và 32-bit, tự lọc bỏ các bản vá hệ thống).
   * Khi chọn nhiều máy, danh sách sẽ **tự gom nhóm** và hiển thị cột **Đã cài trên** (ví dụ `28 / 30 máy`).
3. Dùng ô tìm kiếm để lọc nhanh phần mềm cần gỡ -> chọn phần mềm -> bấm **Gỡ phần mềm đã chọn**.
   * Phần mềm chuẩn **MSI** tự động gỡ im lặng bằng `msiexec /x {GUID} /qn /norestart`.
   * Phần mềm **EXE** ưu tiên dùng `QuietUninstallString`, hoặc kết hợp cờ gỡ im lặng ở ô **Cờ gỡ im lặng bổ sung (EXE)** (mặc định `/S`).
4. Theo dõi kết quả gỡ ở bảng trạng thái phía dưới.

---

### 3.6. Điều Khiển Từ Điện Thoại Android / iPhone (Tích Hợp Sẵn Trong Veyon Master + Hỗ Trợ SSL Cho IP Local)
Không cần cài máy chủ riêng và **không cần chạy thêm file `.bat` nào** — Mobile Server đã được **tích hợp sẵn và tự động chạy mỗi khi bạn mở Veyon Master** trên laptop giáo viên!

1. Trên laptop giáo viên, chỉ cần mở **`Veyon Master`** như bình thường. Mobile Server tự động mở tại cổng `11080`.
2. Trên điện thoại **Android** (cùng mạng Wi-Fi/LAN với laptop), mở trình duyệt **Chrome** và nhập:
   * `http://<IP-laptop>:11080/` (hoặc `https://<IP-laptop>:11080/` nếu đã bật HTTPS trong Veyon Configurator -> WebAPI).
3. Bấm dấu 3 chấm góc trên Chrome -> **Thêm vào màn hình chính (Add to Home Screen)** để dùng toàn màn hình như ứng dụng Android.
4. Bấm **🔑 Đăng nhập** để nhập tên khóa (Key file) hoặc tài khoản Windows -> Chọn phòng máy -> Điều khiển toàn bộ lớp học.

#### Hướng dẫn bật & cài đặt SSL (HTTPS) cho IP Local trên Android
* **Bước 1 (Trên laptop giáo viên):** Mở **Veyon Configurator** -> mục **WebAPI** -> tích chọn **Enable HTTPS** -> bấm **Áp dụng**.
  * Nếu bạn không chỉ định file chứng chỉ riêng, **Veyon Custom sẽ tự động sinh chứng chỉ SSL tự ký chuẩn X.509 v3 có đầy đủ SAN cho toàn bộ địa chỉ IP LAN của laptop (`192.168.x.x`, `10.x.x.x`, `127.0.0.1`)**, hạn dùng 10 năm!
* **Bước 2 (Trên điện thoại Android — để Chrome hiển thị khóa xanh & cài PWA đầy đủ):**
  1. Mở `https://<IP-laptop>:11080/` (lần đầu chọn *Nâng cao -> Tiếp tục truy cập*), sau đó bấm nút **🔒 SSL** ở góc trên bên phải để tải tệp `veyon-local-ca.crt`.
  2. Trên Android vào **Cài đặt -> Bảo mật -> Mã hóa & thông tin đăng nhập -> Cài đặt chứng chỉ -> Chứng chỉ CA** -> chọn tệp `veyon-local-ca.crt` vừa tải.
  3. Mở lại `https://<IP-laptop>:11080/` trên Chrome -> Kết nối HTTPS an toàn tuyệt đối cho IP nội bộ!

*(Lưu ý: Nếu điện thoại không truy cập được cổng `11080`, hãy bấm "Allow access" khi Windows Firewall hỏi trên laptop, hoặc mở cổng TCP `11080` Inbound trên Windows Firewall.)*

---

## 4. Xử Lý Sự Cố Thường Gặp

* **Học sinh vẫn vào được web sau khi bấm "Chặn trang web cụ thể":**
  * Một số trình duyệt (Chrome/Edge) bật sẵn tính năng **Secure DNS (DNS-over-HTTPS / DoH)** sẽ bỏ qua file `hosts`. Hãy tắt *Use secure DNS* trên Chrome/Edge của máy học sinh (hoặc triển khai qua Group Policy: `DnsOverHttpsMode = off`), hoặc dùng chế độ **Chặn toàn bộ Internet** khi thi/kiểm tra.
* **Cài đặt phần mềm `.exe` bị treo quá lâu (timeout):**
  * Nguyên nhân thường do bộ cài `.exe` không nhận đúng tham số cài im lặng và đang chờ bấm *Next* trong nền. Hãy kiểm tra lại loại bộ cài (NSIS `/S`, Inno Setup `/VERYSILENT`, WiX `/quiet`) hoặc ưu tiên dùng bản cài **`.msi`**.
* **Cần build lại sau khi chỉnh sửa mã nguồn:**
  * Chạy script `build-msys2.sh` rồi `package-dist.sh` trong thư mục dự án.
