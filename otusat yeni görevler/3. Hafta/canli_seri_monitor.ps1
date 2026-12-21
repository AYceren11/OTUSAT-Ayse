param(
    [string]$Port = "COM8",
    [int]$Baud = 115200
)

$Host.UI.RawUI.WindowTitle = "OTUSAT Canli Seri Monitor ($Port @ $Baud bps)"
Write-Host "================================================================================" -ForegroundColor Cyan
Write-Host "  OTUSAT Hafta 3 - Canli Sensor Seri Monitoru ($Port @ $Baud bps, 8N1)" -ForegroundColor Cyan
Write-Host "  BMP280 (SPI1) + MPU-6050 (I2C1) -> USART1 -> CP2102" -ForegroundColor White
Write-Host "  Sensoru oynatip veya nefes uflerek canli degisimi izleyebilirsin! (Cikis: Ctrl+C)" -ForegroundColor Yellow
Write-Host "================================================================================" -ForegroundColor Cyan
Write-Host ""

$sp = New-Object System.IO.Ports.SerialPort $Port, $Baud, "None", 8, "One"
$sp.ReadTimeout = 2000

try {
    $sp.Open()
    $sp.DiscardInBuffer()
    while ($true) {
        try {
            $line = $sp.ReadLine().Trim()
            if ($line) {
                $ts = Get-Date -Format "HH:mm:ss"
                Write-Host "[$ts] " -NoNewline -ForegroundColor DarkGray
                Write-Host $line -ForegroundColor Green
            }
        } catch [System.TimeoutException] {
            # Beklemeye devam
        }
    }
}
catch {
    Write-Host "Hata: $_" -ForegroundColor Red
    Write-Host "Not: COM8 baska bir programda aciksa kapatip tekrar deneyin." -ForegroundColor Yellow
    Read-Host "Kapatmak icin Enter'a basin"
}
finally {
    if ($sp.IsOpen) { $sp.Close() }
}
