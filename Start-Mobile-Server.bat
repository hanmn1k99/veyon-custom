@echo off
chcp 65001 >nul
echo ============================================================
echo   VEYON MOBILE MASTER SERVER (Dung cho dien thoai Android)
echo ============================================================
echo.
echo Tren dien thoai Android (cung mang Wi-Fi/LAN), mo Chrome va truy cap:
for /f "tokens=2 delims=:" %%a in ('ipconfig ^| findstr /i "IPv4"') do (
    for /f "tokens=* delims= " %%b in ("%%a") do echo   http://%%b:11080/
)
echo.
echo Nhan Ctrl+C de dung server.
echo ============================================================
"%~dp0veyon-cli.exe" webapi runserver
pause
