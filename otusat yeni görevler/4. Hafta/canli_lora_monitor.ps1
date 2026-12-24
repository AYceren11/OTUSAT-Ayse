param(
  [string]$PortName = "COM8",
  [int]$BaudRate = 115200
)

$Host.UI.RawUI.WindowTitle = "OTUSAT Hafta 4 - Yer Istasyonu (LoRa -> $PortName @ $BaudRate)"
Write-Host "========================================================================" -ForegroundColor Cyan
Write-Host "  OTUSAT Hafta 4 - Canli LoRa Yer Istasyonu ($PortName @ $BaudRate bps)" -ForegroundColor Cyan
Write-Host "  Protokol: 39-Bayt Binary Telemetry (Sync 0xABCD + CRC-16-CCITT)" -ForegroundColor Yellow
Write-Host "  Kapatmak icin: Ctrl+C" -ForegroundColor DarkGray
Write-Host "========================================================================" -ForegroundColor Cyan

$port = New-Object System.IO.Ports.SerialPort $PortName, $BaudRate, None, 8, One
$port.ReadTimeout = 1000
try {
  $port.Open()
  Write-Host "Baglanti acildi! Havadan gelen LoRa paketleri bekleniyor..." -ForegroundColor Green
  while ($true) {
    try {
      $line = $port.ReadLine()
      if ($line -match "CRC OK") {
        Write-Host $line -ForegroundColor Green
      } elseif ($line -match "ERR") {
        Write-Host $line -ForegroundColor Red
      } else {
        Write-Host $line -ForegroundColor Cyan
      }
    } catch [System.TimeoutException] {
    }
  }
} catch {
  Write-Host "HATA: $PortName acilamadi! ($($_.Exception.Message))" -ForegroundColor Red
  Read-Host "Cikmak icin Enter'a basin"
} finally {
  if ($port.IsOpen) { $port.Close() }
}
