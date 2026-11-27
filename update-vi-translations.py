#!/usr/bin/env python3
"""Inject complete Vietnamese translations for Veyon Custom plugins and key Configurator/Master strings."""

import xml.etree.ElementTree as ET
from pathlib import Path

TS_PATH = Path(r"C:\Users\Meyschool - IT\.gemini\antigravity\scratch\veyon-custom\veyon\translations\veyon_vi.ts")

CUSTOM_TRANSLATIONS = {
    "PowerControlFeaturePlugin": {
        "Power": "Nguồn",
        "Click this button to power on, reboot or power down computers.": "Bấm nút này để bật máy, khởi động lại hoặc tắt các máy tính.",
        "Power on": "Bật máy (WOL)",
        "Reboot": "Khởi động lại",
        "Power down": "Tắt máy",
        "Power down now": "Tắt máy ngay",
        "Install updates and power down": "Cài cập nhật và tắt máy",
        "Power down after user confirmation": "Tắt máy sau khi học sinh xác nhận",
        "Power down after timeout": "Hẹn giờ tắt máy",
        "Confirm reboot": "Xác nhận khởi động lại",
        "Do you really want to reboot <b>ALL</b> computers?": "Bạn có chắc muốn khởi động lại <b>TẤT CẢ</b> các máy tính không?",
        "Do you really want to reboot the selected computers?": "Bạn có chắc muốn khởi động lại các máy tính đang chọn không?",
        "Confirm power down": "Xác nhận tắt máy",
        "Do you really want to power down <b>ALL</b> computers?": "Bạn có chắc muốn tắt <b>TẤT CẢ</b> các máy tính không?",
        "Do you really want to power down the selected computers?": "Bạn có chắc muốn tắt các máy tính đang chọn không?",
    },
    "DesktopServicesFeaturePlugin": {
        "Quick Launch": "Khởi chạy nhanh",
        "Click this button to start applications, open websites or manage your quick launch menu.": "Bấm nút này để mở ứng dụng, mở trang web hoặc quản lý danh sách khởi chạy nhanh.",
        "Manage Quick Launch...": "Quản lý danh sách khởi chạy...",
        "Configure saved applications and websites directly without opening Veyon Configurator.": "Cấu hình trực tiếp danh sách ứng dụng và trang web đã lưu mà không cần mở Veyon Configurator.",
        "Run custom application...": "Chạy ứng dụng tùy chỉnh...",
        "Start a custom application on selected computers.": "Khởi chạy một ứng dụng bất kỳ trên các máy đang chọn.",
        "Open custom website...": "Mở trang web tùy chỉnh...",
        "Open a custom website on selected computers.": "Mở một trang web bất kỳ trên các máy đang chọn.",
        'Start application "%1"': 'Mở ứng dụng "%1"',
        'Open website "%1"': 'Mở trang web "%1"',
    },
    "QuickLaunchManagerDialog": {
        "Manage Quick Launch Menu": "Quản lý Menu Khởi chạy nhanh",
        "Application Path / Command": "Đường dẫn ứng dụng / Lệnh",
        "Applications": "Ứng dụng",
        "Website URL": "Địa chỉ trang web (URL)",
        "Websites": "Trang web",
        "Import JSON...": "Nhập file JSON...",
        "Export JSON...": "Xuất file JSON...",
        "Name": "Tên hiển thị",
        "Name:": "Tên hiển thị:",
        "Website URL:": "Địa chỉ trang web:",
        "Application path / command:": "Đường dẫn ứng dụng / lệnh:",
        "https://example.com": "https://vi-du.edu.vn",
        "C:\\Program Files\\...\\app.exe": "C:\\Program Files\\...\\app.exe",
        "Please enter both a name and a path/URL.": "Vui lòng nhập đầy đủ tên hiển thị và đường dẫn/URL.",
        "Add...": "Thêm...",
        "Edit...": "Sửa...",
        "Remove": "Xóa",
        "Move Up": "Di chuyển lên",
        "Move Down": "Di chuyển xuống",
        "Add Website": "Thêm trang web",
        "Add Application": "Thêm ứng dụng",
        "Edit Website": "Sửa trang web",
        "Edit Application": "Sửa ứng dụng",
        "Export Quick Launch List": "Xuất danh sách Khởi chạy nhanh",
        "Import Quick Launch List": "Nhập danh sách Khởi chạy nhanh",
        "JSON files (*.json)": "Tệp JSON (*.json)",
        "Export failed": "Xuất tệp thất bại",
        'Could not write file "%1".': 'Không thể ghi tệp "%1".',
        "Import failed": "Nhập tệp thất bại",
        'Could not read file "%1".': 'Không thể đọc tệp "%1".',
        "Invalid JSON format.": "Định dạng JSON không hợp lệ.",
    },
    "InternetControlFeaturePlugin": {
        "Block or allow internet access and specific websites on client computers": "Chặn hoặc mở truy cập Internet và các trang web cụ thể trên máy học sinh",
        "Internet Control": "Quản lý mạng",
        "Block/unblock full internet access or block specific websites on student computers.": "Chặn/mở toàn bộ Internet hoặc chặn các trang web cụ thể trên máy học sinh.",
        "Block all internet (keep LAN)": "Chặn toàn bộ Internet (giữ mạng LAN)",
        "Block all public internet traffic while keeping LAN and Veyon connections active.": "Chặn toàn bộ kết nối ra Internet công cộng nhưng vẫn giữ mạng LAN và kết nối Veyon.",
        "Unblock internet": "Mở lại Internet",
        "Restore full internet access on selected computers.": "Khôi phục kết nối Internet bình thường trên các máy đang chọn.",
        "Block specific websites...": "Chặn trang web cụ thể...",
        "Choose specific website domains to block on selected computers.": "Chọn danh sách tên miền trang web cần chặn trên các máy đang chọn.",
        "Unblock specific websites": "Gỡ chặn trang web",
        "Remove all website domain blocks on selected computers.": "Gỡ bỏ toàn bộ danh sách chặn trang web trên các máy đang chọn.",
    },
    "WebsiteFilterDialog": {
        "Block Specific Websites (%1 computers)": "Chặn trang web cụ thể (%1 máy tính)",
        "Check the websites you want to block on the selected student computers. This list is saved automatically on this computer without opening Veyon Configurator.": "Tích chọn các trang web muốn chặn trên các máy học sinh đang chọn. Danh sách này được tự động lưu lại trên máy giáo viên mà không cần mở Veyon Configurator.",
        "Enter domain (e.g. facebook.com, youtube.com, tiktok.com)...": "Nhập tên miền cần chặn (vd: facebook.com, youtube.com, tiktok.com)...",
        "Add": "Thêm",
        "Select All": "Chọn tất cả",
        "Unselect All": "Bỏ chọn tất cả",
        "Remove Selected": "Xóa mục đang chọn",
        "Block Checked Websites": "Áp dụng chặn web",
        "Unblock All Websites": "Gỡ chặn tất cả web",
        "Close": "Đóng",
        "Invalid domain name. Example: facebook.com or youtube.com": "Tên miền không hợp lệ. Ví dụ: facebook.com hoặc youtube.com",
    },
    "SoftwareManagementPlugin": {
        "Remotely install and uninstall software on client computers": "Cài đặt và gỡ cài đặt phần mềm từ xa trên máy học sinh",
        "Software": "Phần mềm",
        "Install or uninstall software remotely on client computers.": "Cài đặt hoặc gỡ phần mềm từ xa trên các máy học sinh.",
        "Install software...": "Cài phần mềm từ xa...",
        "Remotely install an MSI, EXE or Winget package on selected computers.": "Cài đặt im lặng bộ cài MSI, EXE hoặc Winget lên các máy đang chọn.",
        "Uninstall software...": "Gỡ phần mềm từ xa...",
        "View installed software on selected computers and uninstall remotely.": "Xem danh sách phần mềm đang cài trên máy học sinh và gỡ cài đặt từ xa.",
        "Installed": "Đã cài đặt",
        "Failed (%1)": "Lỗi (%1)",
        "Error": "Lỗi",
        "Cannot open local file": "Không thể mở tệp cài đặt",
        "Installing...": "Đang cài đặt...",
    },
    "RemoteInstallDialog": {
        "Remote Software Installation (%1 computers)": "Cài phần mềm từ xa (%1 máy tính)",
        "Package Source": "Nguồn bộ cài phần mềm",
        "Local installer (.msi / .exe)": "Tệp cài đặt trên máy này (.msi / .exe)",
        "Network share path (\\\\Server\\Share\\...)": "Đường dẫn mạng chia sẻ (\\\\Server\\Share\\...)",
        "Winget Package ID": "Mã gói Winget (Package ID)",
        "Browse...": "Chọn tệp...",
        "Auto / MSI Standard (/qn /norestart)": "Tự động / Chuẩn MSI (/qn /norestart)",
        "Inno Setup (/VERYSILENT /NORESTART)": "Inno Setup (/VERYSILENT /NORESTART)",
        "NSIS (/S)": "NSIS (/S)",
        "WiX / Burn (/quiet /norestart)": "WiX / Burn (/quiet /norestart)",
        "Custom arguments": "Tham số tùy chỉnh",
        "Silent install preset:": "Mẫu tham số cài im lặng:",
        "Arguments:": "Tham số:",
        "Computer": "Tên máy",
        "Address": "Địa chỉ IP / Host",
        "Status": "Trạng thái",
        "Details": "Chi tiết",
        "Ready": "Sẵn sàng",
        "Start Installation": "Bắt đầu cài đặt",
        "Close": "Đóng",
        "Select local .msi or .exe installer file...": "Chọn tệp cài đặt .msi hoặc .exe trên máy này...",
        "\\\\Server\\Share\\Installers\\app.msi": "\\\\Server\\Share\\Installers\\app.msi",
        "e.g. Google.Chrome or 7zip.7zip": "vd: Google.Chrome hoặc 7zip.7zip",
        "Select Installer Package": "Chọn tệp cài đặt phần mềm",
        "Installers (*.msi *.exe);;All files (*)": "Bộ cài đặt (*.msi *.exe);;Tất cả tệp (*)",
        "Please specify a package source.": "Vui lòng chọn hoặc nhập nguồn bộ cài phần mềm.",
        "The selected installer file does not exist.": "Tệp cài đặt đã chọn không tồn tại.",
        "Uploading...": "Đang gửi tệp...",
        "Installing...": "Đang cài đặt...",
    },
    "RemoteUninstallDialog": {
        "Remote Software Uninstallation (%1 computers)": "Gỡ phần mềm từ xa (%1 máy tính)",
        "Filter software by name or publisher...": "Tìm nhanh phần mềm theo tên hoặc nhà phát hành...",
        "Refresh List": "Làm mới danh sách",
        "Querying %1 computers...": "Đang lấy danh sách từ %1 máy tính...",
        "Software Name": "Tên phần mềm",
        "Version": "Phiên bản",
        "Publisher": "Nhà phát hành",
        "Type": "Loại",
        "Installed On": "Đã cài trên",
        "Computer": "Tên máy",
        "Address": "Địa chỉ IP / Host",
        "Status": "Trạng thái",
        "Details": "Chi tiết",
        "Waiting...": "Đang chờ...",
        "Extra silent flags (non-MSI):": "Cờ gỡ im lặng bổ sung (EXE):",
        "Uninstall Selected": "Gỡ phần mềm đã chọn",
        "Close": "Đóng",
        "Loaded (%1 apps)": "Đã tải (%1 ứng dụng)",
        "Loaded software lists from %1 / %2 computers.": "Đã tải danh sách phần mềm từ %1 / %2 máy tính.",
        "Uninstalled": "Đã gỡ cài đặt",
        "Failed (%1)": "Lỗi (%1)",
        "Querying...": "Đang quét...",
        "MSI": "MSI",
        "Quiet EXE": "EXE (Im lặng)",
        "EXE": "EXE",
        "%1 / %2": "%1 / %2 máy",
        "Please select a software package to uninstall.": "Vui lòng chọn một phần mềm cần gỡ cài đặt.",
        "Confirm Remote Uninstallation": "Xác nhận gỡ phần mềm từ xa",
        "Do you really want to uninstall <b>%1</b> (%2) from <b>%3</b> computer(s)?": "Bạn có chắc muốn gỡ <b>%1</b> (%2) khỏi <b>%3</b> máy tính không?",
        "Uninstalling...": "Đang gỡ cài đặt...",
    },
    "WebApiPlugin": {
        "Mobile / WebAPI": "Mobile / WebAPI",
        "Show Mobile / WebAPI server status, connection links for Android/iOS and SSL certificate.": "Xem trạng thái Mobile / WebAPI Server, đường dẫn kết nối cho điện thoại Android/iOS và xuất chứng chỉ SSL.",
        "Mobile / WebAPI Server": "Điều khiển từ điện thoại (Mobile / WebAPI)",
        "<b>Status:</b> <span style='color:#10b981'>Running</span> (%1, port %2)": "<b>Trạng thái:</b> <span style='color:#10b981'>Đang chạy</span> (%1, cổng %2)",
        "<b>Status:</b> <span style='color:#ef4444'>Stopped</span>": "<b>Trạng thái:</b> <span style='color:#ef4444'>Đã dừng</span>",
        "Stop Server": "Dừng Server",
        "Start Server": "Bật Server",
        "Open one of the addresses below in Chrome on your Android phone (same Wi-Fi/LAN) to control this classroom:": "Mở một trong các đường dẫn bên dưới bằng Chrome trên điện thoại Android (cùng Wi-Fi/LAN) để điều khiển phòng máy:",
        "Copy URL": "Sao chép link",
        "Open in Browser": "Mở trình duyệt",
        "Export SSL Certificate...": "Xuất chứng chỉ SSL...",
        "Close": "Đóng",
        "Copied URL to clipboard:\n%1": "Đã sao chép đường dẫn:\n%1",
        "No SSL certificate found yet. Enable HTTPS in Veyon Configurator -> WebAPI and restart Veyon Master to auto-generate one.": "Chưa có chứng chỉ SSL. Hãy bật HTTPS trong Veyon Configurator -> WebAPI rồi mở lại Veyon Master để tự động tạo.",
        "Export SSL Certificate": "Xuất chứng chỉ SSL",
        "Certificate files (*.crt *.pem)": "Tệp chứng chỉ (*.crt *.pem)",
        "SSL certificate exported successfully.": "Đã xuất chứng chỉ SSL thành công.",
        "Failed to export SSL certificate.": "Không thể xuất chứng chỉ SSL.",
    },
    "BuiltinDirectoryConfigurationPage": {
        "Import CSV/JSON...": "Nhập danh sách (CSV/JSON)...",
        "Export CSV/JSON...": "Xuất danh sách (CSV/JSON)...",
        "You can import or export the locations and computers list directly using CSV (Location,Name,HostAddress,MacAddress) or JSON files.": "Bạn có thể nhập hoặc xuất trực tiếp danh sách phòng máy & máy tính bằng tệp CSV (Phòng máy,Tên máy,Địa chỉ IP/Host,Địa chỉ MAC) hoặc tệp JSON.",
        "Import Locations and Computers": "Nhập danh sách phòng máy & máy tính",
        "CSV or JSON files (*.csv *.json);;CSV files (*.csv);;JSON files (*.json)": "Tệp CSV hoặc JSON (*.csv *.json);;Tệp CSV (*.csv);;Tệp JSON (*.json)",
        "Import failed": "Nhập danh sách thất bại",
        'Could not open file "%1".': 'Không thể mở tệp "%1".',
        "Invalid JSON format for locations and computers.": "Định dạng JSON danh sách phòng máy không hợp lệ.",
        "Import completed": "Nhập danh sách hoàn tất",
        "Successfully imported %1 entries from JSON.": "Đã nhập thành công %1 mục từ tệp JSON.",
        "Successfully imported %1 computer(s) from CSV.": "Đã nhập thành công %1 máy tính từ tệp CSV.",
        "Export Locations and Computers": "Xuất danh sách phòng máy & máy tính",
        "CSV files (*.csv);;JSON files (*.json)": "Tệp CSV (*.csv);;Tệp JSON (*.json)",
        "Export failed": "Xuất danh sách thất bại",
        'Could not write file "%1".': 'Không thể ghi tệp "%1".',
        "Export completed": "Xuất danh sách hoàn tất",
        "Successfully exported locations and computers to JSON.": "Đã xuất danh sách phòng máy & máy tính ra tệp JSON thành công.",
        "Successfully exported %1 computer(s) to CSV.": "Đã xuất thành công %1 máy tính ra tệp CSV.",
    },
}

# Key commonly visible Configurator & Master strings that are unfinished in upstream veyon_vi.ts
EXTRA_CORE_TRANSLATIONS = {
    "General": "Cấu hình chung",
    "Service": "Dịch vụ (Service)",
    "Master": "Máy giáo viên (Master)",
    "Access control": "Kiểm soát truy cập",
    "Authentication keys": "Khóa xác thực",
    "Locations & computers": "Phòng máy & Máy tính",
    "User interface": "Giao diện người dùng",
    "Language:": "Ngôn ngữ:",
    "Style:": "Giao diện:",
    "Color scheme:": "Chế độ màu:",
    "System default": "Mặc định hệ thống",
    "Light": "Sáng",
    "Dark": "Tối",
    "Apply": "Áp dụng",
    "Reset": "Đặt lại",
    "Cancel": "Hủy",
    "OK": "Đồng ý",
    "Save": "Lưu",
    "Close": "Đóng",
    "Help": "Trợ giúp",
    "About": "Giới thiệu",
    "File": "Tệp",
    "Load settings from file": "Tải cấu hình từ tệp",
    "Save settings to file": "Lưu cấu hình ra tệp",
    "Reset configuration": "Khôi phục cấu hình mặc định",
    "Quit": "Thoát",
    "Authentication": "Xác thực",
    "Method:": "Phương thức:",
    "Key file authentication": "Xác thực bằng tệp khóa (Key file)",
    "Logon authentication": "Xác thực bằng tài khoản đăng nhập",
    "Network object directory": "Danh mục phòng máy & máy tính",
    "Backend:": "Nguồn dữ liệu:",
    "Builtin (computers and locations in local configuration)": "Tích hợp sẵn (lưu phòng máy và máy tính trong cấu hình cục bộ)",
    "Logging": "Nhật ký (Log)",
    "Log level:": "Mức độ ghi log:",
    "Log file directory": "Thư mục lưu tệp log",
    "Clear all log files": "Xóa toàn bộ tệp log",
    "Hide tray icon": "Ẩn biểu tượng khay hệ thống",
    "Autostart": "Tự động khởi động cùng hệ thống",
    "Start service": "Khởi động dịch vụ",
    "Stop service": "Dừng dịch vụ",
    "Restart service": "Khởi động lại dịch vụ",
    "Running": "Đang chạy",
    "Stopped": "Đã dừng",
    "Create key pair": "Tạo cặp khóa mới",
    "Import key": "Nhập khóa",
    "Export key": "Xuất khóa",
    "Delete key": "Xóa khóa",
    "Set access group": "Đặt nhóm truy cập",
    "Test authentication": "Kiểm tra xác thực",
    "Monitoring": "Giám sát",
    "Demo": "Trình chiếu",
    "Lock": "Khóa màn hình",
    "Unlock": "Mở khóa",
    "Remote view": "Xem từ xa",
    "Remote control": "Điều khiển từ xa",
    "Text message": "Gửi tin nhắn",
    "Screenshot": "Chụp màn hình",
    "File transfer": "Truyền tệp",
    "Distribute files": "Gửi tệp đến máy học sinh",
    "Collect files": "Thu bài từ máy học sinh",
    "Locations": "Phòng máy",
    "Computers": "Máy tính",
    "Name": "Tên",
    "Host address/IP": "Địa chỉ máy / IP",
    "MAC address": "Địa chỉ MAC",
    "Confirm unsafe actions": "Xác nhận trước các thao tác nguy hiểm",
    "Automatically open computer selection panel": "Tự động mở bảng chọn phòng máy",
    "Hide local computer": "Ẩn máy giáo viên (máy cục bộ)",
    "Hide empty locations": "Ẩn phòng máy trống",
    "Show current location only": "Chỉ hiển thị phòng máy hiện tại",
    "Restrict access to members of certain user groups": "Giới hạn quyền truy cập theo nhóm người dùng",
    "Process access control rules": "Áp dụng quy tắc kiểm soát truy cập",
    "Test": "Kiểm tra",
    "WebAPI": "WebAPI",
    "LDAP Basic": "LDAP cơ bản",
    "LDAP Pro": "LDAP nâng cao",
}


def upsert_context_translations(root: ET.Element, ctx_name: str, mapping: dict[str, str]) -> int:
    ctx_elem = None
    for ctx in root.findall("context"):
        name_el = ctx.find("name")
        if name_el is not None and name_el.text == ctx_name:
            ctx_elem = ctx
            break

    if ctx_elem is None:
        ctx_elem = ET.SubElement(root, "context")
        name_el = ET.SubElement(ctx_elem, "name")
        name_el.text = ctx_name

    existing = {}
    for msg in ctx_elem.findall("message"):
        src = msg.find("source")
        if src is not None and src.text is not None:
            existing[src.text] = msg

    count = 0
    for src_text, vi_text in mapping.items():
        if src_text in existing:
            msg = existing[src_text]
            tr = msg.find("translation")
            if tr is None:
                tr = ET.SubElement(msg, "translation")
            tr.text = vi_text
            tr.attrib.pop("type", None)
        else:
            msg = ET.SubElement(ctx_elem, "message")
            src = ET.SubElement(msg, "source")
            src.text = src_text
            tr = ET.SubElement(msg, "translation")
            tr.text = vi_text
        count += 1
    return count


def main():
    tree = ET.parse(TS_PATH)
    root = tree.getroot()

    # 1. Fill matching unfinished entries across all existing Master & Configurator contexts
    filled_existing = 0
    for ctx in root.findall("context"):
        for msg in ctx.findall("message"):
            src = msg.find("source")
            tr = msg.find("translation")
            if src is None or tr is None or src.text is None:
                continue
            if tr.attrib.get("type") == "unfinished" or not (tr.text or "").strip():
                if src.text in EXTRA_CORE_TRANSLATIONS:
                    tr.text = EXTRA_CORE_TRANSLATIONS[src.text]
                    tr.attrib.pop("type", None)
                    filled_existing += 1

    # 2. Upsert all custom plugin contexts
    added_custom = 0
    for ctx_name, mapping in CUSTOM_TRANSLATIONS.items():
        added_custom += upsert_context_translations(root, ctx_name, mapping)

    ET.indent(tree, space="    ")
    tree.write(TS_PATH, encoding="utf-8", xml_declaration=True)
    print(f"Updated {TS_PATH}: filled {filled_existing} core/config strings, upserted {added_custom} custom plugin strings.")


if __name__ == "__main__":
    main()
