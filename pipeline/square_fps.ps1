# Where each town square's frame rate falls under 30 (the user's of 2026-12-13, docs/square_fps_plan.md): runs a package built by
# package_mistward.ps1 with -RDSquareMap (RD/RDSquareFps.cpp: each city's square and a band round it, point by point, four ways each, with
# the NPCs near and on screen), full screen at the desktop's own size (4K here) with the game's own upscaler and quality, and keeps the
# lines in claude_ue5\SourceArt\perf16\squarefps_<label>.txt. Then pipeline/blender_numpy/square_fps_doc.py reads the kept files.
# Args: -Out <package directory> -Label <name> [-Cities "Brokenspire,Heaven"] [-Hours "12,0"] [-Step 6] [-Ring 12] [-Settle 1]
#   [-Measure 2.5] [-Recheck <file of "<city>|<hour>|<x m>|<y m>" lines>] [-Res 3840x2160] [-HoursLimit 12] [-PlayerSettings] (the
#   player's saved settings instead of the game's defaults) [-HourTick] (the hour set every frame, as the maps of 2026-12-13 were
#   measured; PR #257's review set it only when the clock has moved: the same 12 points read 25.6, 23.4 with the fix, then 22.5 fps, the
#   machine slowing through the three games (squarefps_ab_*.txt): no difference the runs can show)
# The dynamic resolution near the squares (docs/square_dynres_plan.md): -AB measures each way in turn with rd.SquareDynRes off, on, off
#   (-Modes "on,away": the rule on, then parked, which draws as off; "off" switches it off, and the GPU is slow for up to 30 s after), -Shares "50,42,35" adds fixed shares, -Shots keeps a picture of each way and mode from the square's middle in
#   claude_ue5\Saved\squaredynres\<label> (ignored; square_dynres_doc.py crops them for the docs), -ABSettle 3 the settle of a mode, -OffWait 12 the seconds "off" waits after the rule let go (the switch off's slow frames; "away" and "awayoff" modes measure leaving in place),
#   -SdrVars "ParkHow=1,UnparkReset=0" sets rd.SquareDynRes<name> variables from the command line; -DynRes <n> starts the game with rd.SquareDynRes <n> for an ordinary map run: without it the game's default, on (1) since the plan's PR 3; -DynRes 0 for a map comparable with docs/square_fps.md's earlier TSR maps (made with the rule off).
# Compare readings only from games run close together: that afternoon the same points read 28.2 in the morning's games and 20 to 25 later.
# The player's saves and settings are kept and put back, as perf_mistward.ps1 does (it shares its kept folder's way).
# Run three cities a game at most: the six-city run of 2026-12-13 read Kethrys Spire, its fifth city four hours in, at 9 fps against 26 in a
# fresh game (the GPU 99 % busy at 98 W against 159 W fresh, its memory full): square_fps_doc.py's --drop leaves such a city's lines out.
param([string]$Out = "", [string]$Label = "run", [string]$Cities = "", [string]$Hours = "12", [double]$Step = 6, [double]$Ring = 12,
      [double]$Settle = 1, [double]$Measure = 2.5, [string]$Recheck = "", [string]$Res = "", [double]$HoursLimit = 12, [switch]$PlayerSettings, [switch]$HourTick,
      [switch]$AB, [string]$Modes = "", [string]$Shares = "", [switch]$Shots, [double]$ABSettle = 3, [double]$OffWait = 12, [int]$DynRes = -1, [string]$SdrVars = "")
$repo = Split-Path -Parent $PSScriptRoot
if (-not $Out) { $Out = "$repo\builds\squarefps" } elseif (-not [IO.Path]::IsPathRooted($Out)) { $Out = Join-Path (Get-Location).Path $Out }
$exe = "$Out\Windows\claude_ue5.exe"
if (-not (Test-Path $exe)) { "no package at $exe"; exit 1 }
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices;
public static class RDSqfWin {
    [DllImport("user32.dll")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c);
    [DllImport("user32.dll")] public static extern int GetSystemMetrics(int i);
}
'@
if (-not $Res) { [void][RDSqfWin]::SetThreadDpiAwarenessContext([IntPtr](-4)); $Res = "{0}x{1}" -f [RDSqfWin]::GetSystemMetrics(0), [RDSqfWin]::GetSystemMetrics(1) }
$w, $h = $Res -split "x"
"package $Out, $Res, cities '$Cities', hours $Hours, every $Step m, $Ring m round, settle $Settle s, measure $Measure s"
$gus = @((Join-Path $env:LOCALAPPDATA "claude_ue5\Saved\Config\Windows\GameUserSettings.ini"), (Join-Path $Out "Windows\claude_ue5\Saved\Config\Windows\GameUserSettings.ini"))
$saveDirs = @((Join-Path $env:LOCALAPPDATA "claude_ue5\Saved\SaveGames"), (Join-Path $Out "Windows\claude_ue5\Saved\SaveGames"))
$savesKept = Join-Path $env:TEMP "rd_perf_saves_kept"
$kept = @{}
if (Test-Path $savesKept) { "the player's saves and settings kept by a run that was stopped: put back from $savesKept at the end" }
else {
    New-Item -ItemType Directory -Force $savesKept | Out-Null
    for ($i = 0; $i -lt $saveDirs.Count; $i++) { if (Test-Path $saveDirs[$i]) { Copy-Item $saveDirs[$i] (Join-Path $savesKept "$i") -Recurse } }
    for ($i = 0; $i -lt $gus.Count; $i++) { if (Test-Path $gus[$i]) { Copy-Item $gus[$i] (Join-Path $savesKept "gus$i.ini") } else { Set-Content -Path (Join-Path $savesKept "gus$i.none") -Value "" } }
}
for ($i = 0; $i -lt $gus.Count; $i++) {
    $k = Join-Path $savesKept "gus$i.ini"; $none = Join-Path $savesKept "gus$i.none"
    $kept[$gus[$i]] = if (Test-Path $k) { , [byte[]][IO.File]::ReadAllBytes($k) } elseif (Test-Path $none) { $null } elseif (Test-Path $gus[$i]) { , [byte[]][IO.File]::ReadAllBytes($gus[$i]) } else { $null }
}
# (the game's defaults, not the player's choices: the settings files (the upscaler, the scalability groups, the crowd, the structures) are
#  set aside for the run, kept above and put back after, and TSR named on the command line; -PlayerSettings runs with the player's own. The
#  first try ran with the player's DLSS Ultra Performance and resolution group 0)
if (-not $PlayerSettings) { foreach ($g in $gus) { if (Test-Path $g) { Remove-Item $g -Force } }; "the player's settings set aside: the game's defaults" }
$bin = (Join-Path $Out "Windows\claude_ue5\Binaries\Win64").ToLower()
$tag = $Label -replace '[^A-Za-z0-9]+', '_'
$file = Join-Path $env:TEMP "rd_squarefps_$tag.txt"
if (Test-Path $file) { Remove-Item $file -Force }
$keep = Join-Path $repo "claude_ue5\SourceArt\perf16\squarefps_$tag.txt"
$ok = $false
try {
    $a = @("-RDStartHero=Warrior", "-RDSquareMap=`"$file`"", "-ResX=$w", "-ResY=$h", "-fullscreen", "-nosound",
           "-RDSquareMapHours=$Hours", "-RDSquareMapStep=$Step", "-RDSquareMapRing=$Ring", "-RDSquareMapSettle=$Settle", "-RDSquareMapMeasure=$Measure")
    if (-not $PlayerSettings) { $a += "-RDUpscaler=0" }
    if ($HourTick) { $a += "-RDSquareMapHourTick" }
    if ($AB) { $a += "-RDSquareMapAB"; $a += "-RDSquareMapABSettle=$ABSettle"; $a += "-RDSquareMapOffWait=$OffWait" }
    if ($Modes) { $a += "-RDSquareMapModes=$Modes" }
    if ($Shares) { $a += "-RDSquareMapShares=$Shares" }
    if ($Shots) { $shotDir = Join-Path $repo "claude_ue5\Saved\squaredynres\$tag"; New-Item -ItemType Directory -Force $shotDir | Out-Null; $a += "-RDSquareMapShots=`"$shotDir`"" }
    if ($DynRes -ge 0) { $a += "-RDSquareDynRes=$DynRes" }
    if ($SdrVars) { $a += "-RDSquareDynResVars=$SdrVars" }
    if ($Cities) { $a += "-RDSquareMapCities=`"$Cities`"" }
    if ($Recheck) { if (-not [IO.Path]::IsPathRooted($Recheck)) { $Recheck = Join-Path (Get-Location).Path $Recheck }; $a += "-RDSquareMapRecheck=`"$Recheck`"" }
    $t0 = Get-Date
    $l = Start-Process -FilePath $exe -ArgumentList $a -PassThru
    $p = $null
    for ($s = 0; $s -lt 30 -and -not $p; $s++) { Start-Sleep 1; $p = Get-Process "claude_ue5*" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.ToLower().StartsWith($bin) -and $_.StartTime -ge $t0.AddSeconds(-1) } | Select-Object -First 1 }
    $limit = [int]($HoursLimit * 3600); $lastJob = ""
    if ($p) {
        for ($s = 0; $s -lt $limit -and -not $p.HasExited; $s += 30) {
            Start-Sleep 30
            if (Test-Path $file) {
                $tail = @(Get-Content $file -Tail 400 -Encoding UTF8)
                if ($tail -contains "sqmap|done") { $ok = $true; break }
                $j = @($tail | Where-Object { $_ -like "sqmap|job|*" -or $_ -like "sqmap|jobdone|*" -or $_ -like "sqmap|jobskip|*" -or $_ -like "sqmap|wait|*" }) | Select-Object -Last 1
                if ($j -and $j -ne $lastJob) { "{0:N0} min: {1}" -f ((Get-Date) - $t0).TotalMinutes, $j; $lastJob = $j }
            }
        }
    } else { "the game did not start" }
    Start-Sleep 5
    foreach ($q in @($p, $l)) { if ($q -and -not $q.HasExited) { Stop-Process -Id $q.Id -Force -Confirm:$false } }
    Start-Sleep 3
    if (Test-Path $file) {
        $lines = @(Get-Content $file -Encoding UTF8)
        if (@($lines | Where-Object { $_ -eq "sqmap|done" }).Count) { $ok = $true }
        "SQUAREFPS {0}: {1} lines, {2} points measured ({3} ways), {4:N0} min, done {5}" -f $Label, $lines.Count, @($lines | Where-Object { $_ -like "sqmap|pt|*" } | ForEach-Object { ($_ -split '\|')[2..4] -join '|' } | Sort-Object -Unique).Count,
            @($lines | Where-Object { $_ -like "sqmap|pt|*" }).Count, ((Get-Date) - $t0).TotalMinutes, $ok
        $lines | Where-Object { $_ -like "sqmap|info|*" -or $_ -like "sqmap|job*" } | ForEach-Object { "    $_" }
        New-Item -ItemType Directory -Force (Split-Path $keep) | Out-Null; Copy-Item $file $keep -Force; "kept: $keep"
    } else { "no lines written" }
}
finally {
    foreach ($g in $gus) { if ($null -ne $kept[$g]) { [IO.File]::WriteAllBytes($g, $kept[$g]) } elseif (Test-Path $g) { Remove-Item $g -Force } }
    for ($i = 0; $i -lt $saveDirs.Count; $i++) { $k = Join-Path $savesKept "$i"; if (Test-Path $saveDirs[$i]) { Remove-Item $saveDirs[$i] -Recurse -Force }; if (Test-Path $k) { Copy-Item $k $saveDirs[$i] -Recurse } }
    Remove-Item $savesKept -Recurse -Force
    "the game's settings and saves put back as they were"
}
if (-not $ok) { exit 1 }
exit 0
