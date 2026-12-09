param(
    [string]$EngineDir = "D:\Epic Games\UE_5.8\UE_5.8",
    [string]$Configuration = "Development"
)

$UBT = Join-Path $EngineDir "Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe"
$ProjectFile = Join-Path $PSScriptRoot "WormsMayhem.uproject"

if (-not (Test-Path $UBT)) {
    Write-Error "UnrealBuildTool.exe nicht gefunden unter: $UBT (Ist UE 5.8 fertig installiert?)"
    exit 1
}

# Editor-Target bauen.
& $UBT WormsMayhemEditor Win64 $Configuration -Project="$ProjectFile" -WaitMutex -FromMsBuild
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# Game-Target bauen (P5.1: Standalone-Spielbarkeit).
& $UBT WormsMayhem Win64 $Configuration -Project="$ProjectFile" -WaitMutex -FromMsBuild
exit $LASTEXITCODE
