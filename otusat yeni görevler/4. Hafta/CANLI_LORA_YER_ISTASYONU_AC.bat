@echo off
chcp 65001 >nul
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0canli_lora_monitor.ps1" -PortName COM8 -BaudRate 115200
