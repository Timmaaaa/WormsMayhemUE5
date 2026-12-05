param(
    [string]$EngineDir = "D:\Epic Games\UE_5.5",
    [string]$Configuration = "Development"
)

$UBT = Join-Path $EngineDir "Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe"
$ProjectFile = Join-Path $PSScriptRoot "WormsMayhem.uproject"

if (-not (Test-Path $UBT)) {
    Write-Error "UnrealBuildTool.exe nicht gefunden unter: $UBT (Ist UE 5.5 fertig installiert?)"
    exit 1
}

& $UBT WormsMayhemEditor Win64 $Configuration -Project="$ProjectFile" -WaitMutex -FromMsBuild
exit $LASTEXITCODE
