param([System.Net.IPAddress]$ListenAddress = [System.Net.IPAddress]::Loopback)
$ErrorActionPreference = 'Stop'
if ($ListenAddress.AddressFamily -ne [System.Net.Sockets.AddressFamily]::InterNetwork -or
    $ListenAddress.Equals([System.Net.IPAddress]::Any)) {
    throw 'Choose the IPv4 address of the interface players will connect to.'
}
# serve.js runs the game and the multiplayer relay on one port
$gameUrl = "http://${ListenAddress}:8788/"
$node = (Get-Command node).Source
foreach ($file in 'index.html','avp.js','assets.js','avp.wasm','avp.data') {
    if (!(Test-Path (Join-Path $PSScriptRoot "build-web/$file") -PathType Leaf)) {
        throw "Missing build-web/$file. Build the web game first (see WEB_MULTIPLAYER.md)."
    }
}
function Test-Ready($url, $expected) {
    try { return (Invoke-WebRequest -UseBasicParsing $url -TimeoutSec 2).Content.Contains($expected) }
    catch { return $false }
}
function Start-AvpService($script, $url, $expected, $bind, $option = '') {
    if (Test-Ready $url $expected) { return }
    $service = Start-Process $node -WorkingDirectory $PSScriptRoot -ArgumentList "web-multiplayer/$script $bind $option" -WindowStyle Hidden -PassThru
    for ($i = 0; $i -lt 25; $i++) {
        if (Test-Ready $url $expected) { return }
        if ($service.HasExited) { break }
        Start-Sleep -Milliseconds 200
    }
    throw "Could not start $script at $url"
}
Start-AvpService 'serve.js' "${gameUrl}health" 'avp ready' $ListenAddress
Write-Output "Open $gameUrl on each player's browser."
Start-Process $gameUrl
