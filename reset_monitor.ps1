# Reset ESP32 via DTR/RTS and monitor
$port = New-Object System.IO.Ports.SerialPort COM3,115200,None,8,one
$port.DtrEnable = $true
$port.RtsEnable = $true
$port.Open()
Start-Sleep -Milliseconds 100
$port.DtrEnable = $false
$port.RtsEnable = $false
Start-Sleep -Milliseconds 100
$port.DtrEnable = $true
Start-Sleep -Milliseconds 500

$sw = [System.Diagnostics.Stopwatch]::StartNew()
while ($sw.Elapsed.TotalSeconds -lt 45) {
    try {
        $line = $port.ReadLine()
        Write-Host $line
    } catch {
        Start-Sleep -Milliseconds 100
    }
}
$port.Close()
