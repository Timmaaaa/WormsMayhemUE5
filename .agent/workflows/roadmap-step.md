---
description: Execute the next open item from ROADMAP.md with full build, automation test, and state sync
---

1. Read `QWEN.md`, `ROADMAP.md`, and `CURRENT_STATE_AND_TODOs.md`.
2. Identify the highest-priority unchecked (`[ ]`) item in `ROADMAP.md`.
3. Implement the complete C++ / Python asset generation / UMG wiring (no `[~]` partial stubs).
4. Run `.\build_ue5.ps1` and verify exit code `0`.
5. Run `"D:\Epic Games\UE_5.8\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\REPOSITORY\WormsMayhemUE5\WormsMayhem.uproject" -ExecCmds="Automation RunTests Worms;Quit" -unattended -nopause -NullRHI -log` and verify 0 failures.
6. Update `ROADMAP.md` and `CURRENT_STATE_AND_TODOs.md` with `[x]` and commit the changes.