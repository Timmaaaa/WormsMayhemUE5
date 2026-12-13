param(
    [string]$BaseUrl = "http://127.0.0.1:8080/v1",
    [string]$ApiKey = "local-no-key-needed",
    [switch]$NoWhatsApp,
    [switch]$StopWhatsApp
)

$BridgeDir    = "D:\REPOSITORY\WormsMayhemUE5\Tools\WhatsAppBridge"
$BridgeScript = Join-Path $BridgeDir "wa_qwen_bridge.mjs"
$CredsFile    = Join-Path $BridgeDir "wa_auth\creds.json"
$BridgeLog    = Join-Path $BridgeDir "bridge.log"
$BridgeErrLog = Join-Path $BridgeDir "bridge.err.log"

$ExistingBridge = Get-CimInstance Win32_Process -Filter "Name = 'node.exe'" -ErrorAction SilentlyContinue |
    Where-Object { $_.CommandLine -like "*wa_qwen_bridge.mjs*" }

if ($StopWhatsApp) {
    if ($ExistingBridge) {
        $ExistingBridge | ForEach-Object { Stop-Process -Id $_.ProcessId -Force }
        Write-Host "[WhatsApp Bridge] Stopped background process." -ForegroundColor Yellow
    } else {
        Write-Host "[WhatsApp Bridge] Not currently running." -ForegroundColor DarkGray
    }
    exit 0
}

if (-not $NoWhatsApp -and (Test-Path $BridgeScript)) {
    if ($ExistingBridge) {
        Write-Host "[WhatsApp Bridge] Already running in background (PID: $($ExistingBridge.ProcessId -join ', '))." -ForegroundColor DarkGray
    } elseif (Test-Path $CredsFile) {
        Start-Process -FilePath "node" `
            -ArgumentList "wa_qwen_bridge.mjs" `
            -WorkingDirectory $BridgeDir `
            -WindowStyle Hidden `
            -RedirectStandardOutput $BridgeLog `
            -RedirectStandardError $BridgeErrLog
        Write-Host "[WhatsApp Bridge] Auto-started silently in background." -ForegroundColor Green
    } else {
        Write-Host "[WhatsApp Bridge] Not paired yet. Run 'node Tools\WhatsAppBridge\wa_qwen_bridge.mjs' once to scan the QR code." -ForegroundColor Yellow
    }
}

$env:OPENAI_BASE_URL    = $BaseUrl
$env:OPENAI_API_KEY     = $ApiKey
$env:ENABLE_TOOL_SEARCH = "false"

Write-Host "Connecting Qwen Code CLI (Auto Ctrl+Y watcher active) to $BaseUrl ..." -ForegroundColor Cyan
node "D:\REPOSITORY\WormsMayhemUE5\qwen_auto_ctrly.mjs" @args