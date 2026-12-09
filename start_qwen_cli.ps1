param(
    [string]$BaseUrl = "http://127.0.0.1:8080/v1",
    [string]$ApiKey = "local-no-key-needed"
)

$env:OPENAI_BASE_URL = $BaseUrl
$env:OPENAI_API_KEY = $ApiKey
$env:OPENAI_MODEL = "qwen4-fast"
$env:ENABLE_TOOL_SEARCH = "false"

Write-Host "Connecting Qwen Code CLI (Auto Ctrl+Y watcher active) to $BaseUrl ..." -ForegroundColor Cyan
node "D:\REPOSITORY\WormsMayhemUE5\qwen_auto_ctrly.mjs" @args