$port = New-Object System.IO.Ports.SerialPort COM3,115200,None,8,one
$port.ReadTimeout = 30000
$port.Open()
$sw = [System.Diagnostics.Stopwatch]::StartNew()
while ($sw.Elapsed.TotalSeconds -lt 35) {
    try {
        $line = $port.ReadLine()
        Write-Host $line
    } catch {
        Start-Sleep -Milliseconds 100
    }
}
$port.Close()
