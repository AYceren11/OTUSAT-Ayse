@echo off
title OTUSAT Canli Seri Monitor (COM8 @ 115200)
powershell.exe -NoExit -ExecutionPolicy Bypass -File "%~dp0canli_seri_monitor.ps1"
