# The editor's session for claude-ue5: one editor only, launched past the "Wait for ZenServer?" dialog, its Python node
# pinged with -cmatch "^NODE" (case-insensitive "NODE" also matched ue_exec's "no remote nodes found").
#
#   editor.ps1 status            the editor's process, windows and node
#   editor.ps1 launch            refuses while any UnrealEditor runs; waits for the node (answers the Zen dialog No)
#   editor.ps1 quit              quits through ue_exec (retrying while busy) and waits until no process is left
#   editor.ps1 restart           quit, then launch
#   editor.ps1 build [-Config Development]   quit, stop the crash reporter, pipeline\build_cpp.ps1, launch
#   editor.ps1 gc                runs `obj gc` in the editor
#
# -Repo (default: the git root of the current folder), -Engine (default: $env:UE_EDITOR or UE 5.9's editor).
param([Parameter(Position = 0)][ValidateSet("status", "launch", "quit", "restart", "build", "gc")][string]$Action = "status",
      [string]$Repo = "", [string]$Engine = "", [string]$Config = "Development", [int]$WaitSeconds = 1500)

if (-not $Repo) { $Repo = (git rev-parse --show-toplevel 2>$null); if (-not $Repo) { $Repo = (Get-Location).Path } }
$Repo = (Resolve-Path $Repo).Path
if (-not $Engine) { $Engine = if ($env:UE_EDITOR) { $env:UE_EDITOR } else { "E:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" } }
$uproject = Join-Path $Repo "claude_ue5\claude_ue5.uproject"
$exec = Join-Path $Repo "pipeline\blender_numpy\ue_exec.py"
$py = if ($env:UE_PY) { $env:UE_PY } else { "python" }
Set-Location $Repo

function Test-Node { $o = & $py $exec --ping 2>&1 | Out-String; return ($o -cmatch "(?m)^NODE") }
function Get-Editors { @(Get-Process UnrealEditor -ErrorAction SilentlyContinue) }

function Answer-Zen([string]$Answer = "No") {
    Add-Type @"
using System; using System.Runtime.InteropServices;
public class RDZen { [DllImport("user32.dll")] public static extern IntPtr FindWindow(string c, string t);
[DllImport("user32.dll")] public static extern IntPtr FindWindowEx(IntPtr p, IntPtr a, string c, string t);
[DllImport("user32.dll")] public static extern IntPtr SendMessage(IntPtr h, uint m, IntPtr w, IntPtr l); }
"@ -ErrorAction SilentlyContinue
    $w = [RDZen]::FindWindow([NullString]::Value, "Wait for ZenServer?")          # ($null is handed over as "", which no window class is: the dialog was never found)
    if ($w -eq [IntPtr]::Zero) { return $false }
    $b = [RDZen]::FindWindowEx($w, [IntPtr]::Zero, "Button", $Answer)
    if ($b -eq [IntPtr]::Zero) { $b = [RDZen]::FindWindowEx($w, [IntPtr]::Zero, "Button", "&" + $Answer) }
    if ($b -eq [IntPtr]::Zero) { return $false }
    [void][RDZen]::SendMessage($b, 0x00F5, [IntPtr]::Zero, [IntPtr]::Zero)
    return $true
}

function Quit-Editor {
    for ($i = 0; $i -lt 12 -and (Get-Editors).Count; $i++) {
        & $py $exec -c "import unreal; unreal.SystemLibrary.quit_editor()" 2>&1 | Out-Null
        $t = 0; while ((Get-Editors).Count -and $t -lt 60) { Start-Sleep 5; $t += 5 }
    }
    if ((Get-Editors).Count) { Write-Host "EDITOR STILL RUNNING (not stopped by force: stop it yourself if it hangs)"; return $false }
    Write-Host "editor closed"; return $true
}

function Launch-Editor {
    if ((Get-Editors).Count) { Write-Host "AN EDITOR IS RUNNING: not launching"; return $false }
    Start-Process $Engine "`"$uproject`""
    $t = 0
    while ($t -lt $WaitSeconds) {
        Start-Sleep 15; $t += 15
        if (Answer-Zen "No") { Write-Host "the ZenServer dialog answered No at $t s" }
        if (Test-Node) { Write-Host "up after $t s"; break }
    }
    Start-Sleep 30
    $n = (Get-Editors).Count; $up = Test-Node
    Write-Host ("editors: $n, node: $up")
    return ($n -eq 1 -and $up)
}

switch ($Action) {
    "status" {
        $e = Get-Editors
        "editors: " + $e.Count + $(if ($e) { " (pid " + ($e.Id -join ", ") + ", window '" + $e[0].MainWindowTitle + "')" } else { "" })
        "node: " + (Test-Node)
    }
    "launch" { if (-not (Launch-Editor)) { exit 1 } }
    "quit" { if (-not (Quit-Editor)) { exit 1 } }
    "restart" { if (-not (Quit-Editor)) { exit 1 }; if (-not (Launch-Editor)) { exit 1 } }
    "build" {
        if (-not (Quit-Editor)) { exit 1 }
        Get-Process CrashReportClientEditor -ErrorAction SilentlyContinue | Stop-Process -Force
        & (Join-Path $Repo "pipeline\build_cpp.ps1") -Config $Config
        if ($LASTEXITCODE -ne 0) { "BUILD FAILED"; exit 1 }
        if (-not (Launch-Editor)) { exit 1 }
    }
    "gc" { & $py $exec -c "import unreal; unreal.SystemLibrary.execute_console_command(None, 'obj gc'); print('obj gc done')" }
}
exit 0
