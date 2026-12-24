# The frame rate of the packaged game in every city and every biome (the list of 2026-11-22: docs/performance.md, before and after its
# changes). Runs a package built by package_mistward.ps1 with -RDPerf (RD/RDList16.cpp: each city's square and a street by the map's
# travel, then each biome at its nearest site to Brokenspire, settled 20 s and measured 15 s), full screen, at each resolution asked,
# then writes the results into docs/performance.md under the heading given (pipeline/blender_numpy/perf_doc.py).
# The list of 2026-11-26 (docs/improvements17.txt): -Structures closed|immersive runs the game in that mode for buildings
#   (-RDStructures), -WildsOnly measures the cities and biomes only (not the castle's and fortress's halls), -PlacesFrom <file> replays
#   that file's places (the same places in both modes and at both resolutions). Give each mode's run its own -Label ("CLOSED17 closed",
#   "CLOSED17 immersive", never a BEFORE one: that would replace the reference every later run replays) and -NoDoc, then write the
#   tables with perf_doc.py <performance.md> "Closed Structures" <the kept files, named ..._closed_<res>.txt / ..._immersive_<res>.txt>.
# The list of 2026-12-01 (docs/improvements21.txt): -Upscaler <0..5> runs the game with that upscaler (-RDUpscaler: 0 TSR, 1 DLAA, 2 DLSS
#   Quality, 3 Balanced, 4 Performance, 5 Ultra Performance; on a card without DLSS the game draws with TSR and its perf|info line says so).
# Args: -Out <package directory> (default builds\mistward_castle) -Label "BEFORE LIST16 changes" [-Res 3840x2160,1920x1080] (default:
#   the desktop's alone: at the engine's default screen percentage a 4K screen renders about 1920 x 1080 before its upscale, and the
#   two read the same in BEFORE's first run) [-Py <python>] [-NoDoc] (measure only)
# The list of 2026-12-05 (docs/improvements24.txt): -Crowd <0..2> runs the game with the squares' crowd at Low, Medium or High (-RDCrowd:
#   40, 60 or 80 members by day); with -PlacesFrom a file of the squares' places alone, two runs read the crowd's cost.
# The list of 2026-12-07 (docs/improvements25.txt, PR 1: RD/RDList25a.cpp): beside each place's perf| line the game writes cpu25| lines
#   (the game, render and RHI threads, each thread's share of a core, the task graph's workers, each core's load, the game thread's frame
#   by the town's systems) and gpu25| lines (the GPU's frame, draw calls, primitives, skeletal meshes drawn; the GPU's passes from
#   ProfileGPU's captures only in a Development package: a Shipping or Test build compiles ProfileGPU, the GPU stats and trace out).
#   -Hide <townsfolk,workers,crowd,anim> runs with those hidden (-RDHide25: the townsfolk or the square's workers hidden and not ticking,
#   the crowd off, the people's skeletal meshes not ticking), -Only <kind>:<name>[:<hour>],... measures those places alone (-RDPerfOnly:
#   names without spaces, "*" any; the wilds' leg alone), -NoProfile skips the cpu25/gpu25 lines (-RDNoProfile25), -GpuCaptures <n> ProfileGPU captures a place
#   (default 5), -Trace an Unreal Insights trace of each place's measure (cpu,gpu,frame,task,bookmark) into <Out>\perf25_traces\<label>_<res>
#   (a Development package; with no -Only the three squares at noon: Brokenspire, Heaven, Graymourne). A label is refused only when it is
#   the reference's own ("BEFORE LIST16 changes", whose places every later run replays).
# The list of 2026-12-11 (docs/improvements27.txt, PR 1: RD/RDList27a.cpp): -Quality27 <0|1|2> runs the game with rd.Quality27 at that value
#   (-RDQuality27: 0 the light at the player's groups, 1 Global Illumination, Reflections and Shadows lowered from Epic to High in the cities
#   and the worst biomes, 2 everywhere); the run's perf25|run line says quality27=<n> and each place's q27| line the groups it was measured
#   at. Two runs of one package with -PlacesFrom one places file and labels ending "q27off" / "q27on" (their files ..._q27off_<WxH>.txt,
#   ..._q27on_<WxH>.txt), -NoDoc, then perf_doc.py <performance.md> "List 27: Lumen and shadows at High" <the four files>.
#   Each change of the groups measured since the place before is a q27change| line after the place's q27| line ("q27change|<kind>|<name>|
#   <hour>|<n>|<t>|<down/up>|<why [groups]>|<from>|<to>|<set ms>|<cover>|<before max ms>|<before mean>|<after max ms>|<after mean>|
#   <after frames>|<done>|<step>"): the package's own hitch, printed below as each change's longest frame after it less the mean before it.
# The user's of 2026-12-13 (docs/square_dynres_plan.md, PR 3): -SquareDynRes <0|1|2> runs the game with rd.SquareDynRes at that value
#   (-RDSquareDynRes: dynamic resolution near the squares); -Halls keeps the castle's and the fortress's first halls with -Only (which
#   measures the wilds' places alone otherwise): a Development package's log says where the rule held (RDSQUAREDYNRES lines).
# The list of 2026-12-17 (docs/improvements29.txt, PR 9: RD/RDList29h.cpp): -Hours 7,11,17,18 measures each city's square and street at
#   those hours instead of noon and midnight (-RDPerfHours; the homes and biomes as before; with -PlacesFrom a file that has only noon's
#   places, every hour stands at noon's place), -Clock lets the town's clock (and the sun) run while each place is measured (-RDPerfClock29;
#   without it the hour is held every frame, the sun still, as every earlier run), -Dusk29 <0|1> runs with rd.Dusk29 at that value and
#   -Dusk29Sun <0|1|2> with rd.Dusk29Sun (-RDDusk29, -RDDusk29Sun). Each town place's "dusk29|<kind>|<name>|<hour>|<rd.Dusk29>|<sun mode>|
#   <clock>|<sun elevation>|<sun casting>|<frames>|<sun turns>|<frames held uncached>|<clutter static>/<eligible>" line follows its perf line.
#   The dusk's A/B: one package, one -PlacesFrom, -Only square:Brokenspire -Hours 7,11,17,18 -Clock, labels ending "dusk29off" / "dusk29on"
#   with -Dusk29 0 / 1, -NoDoc, then perf_doc.py <performance.md> "List 29: the square at dawn and dusk" <the files>.
# The list of 2026-12-19 (docs/improvements30.txt, PR 8: RD/RDList30f.cpp): -Cvars "rd.<name>=<value>;..." sets those variables as the
#   game starts (-RDCvars: any package; in Shipping only rd.*), each read back into a cvars30| line of the file, a mismatch ending the run
#   (its leg not done); -ExecCmds "<cmd>,<cmd>" the engine's own -ExecCmds (a Development package: the engine's variables).
#   -GpuLog runs nvidia-smi beside the game every 2 s into <package>\perf30_gpu\<label>_<res>.csv (out of the repository) and prints
#   the busy samples' power, clocks, video memory and throttle reasons, and the "slow spells" (90 % busy or more under 70 % of the
#   run's own peak power for 10 s or more: the state docs/square_fps.md names, 9 fps at 98 W against 26 at 159 W), so a slow run says what the GPU was doing.
#   (nvidia-smi writes its file in blocks of 4 KB and is stopped hard: the last minute or so of a run is not in it.)
param([string]$Out = "", [string]$Label = "BEFORE LIST16 changes", [string[]]$Res = @(), [string]$Py = "python", [switch]$NoDoc,
      [string]$Structures = "", [switch]$WildsOnly, [string]$PlacesFrom = "", [int]$Upscaler = -1, [int]$Crowd = -1,
      [string]$Hide = "", [string]$Only = "", [switch]$NoProfile, [int]$GpuCaptures = -1, [switch]$Trace, [int]$Quality27 = -1,
      [int]$SquareDynRes = -1, [switch]$Halls, [string[]]$Hours = @(), [switch]$Clock, [int]$Dusk29 = -1, [int]$Dusk29Sun = -1,
      [string]$Cvars = "", [string]$ExecCmds = "", [switch]$GpuLog)
$repo = Split-Path -Parent $PSScriptRoot
if (-not $Out) { $Out = "$repo\builds\mistward_castle" } elseif (-not [IO.Path]::IsPathRooted($Out)) { $Out = Join-Path (Get-Location).Path $Out }
$refTag = "BEFORE_LIST16_changes"
if (($Structures -or $PlacesFrom -or $WildsOnly -or $Hide -or $Only -or $Trace -or $Quality27 -ge 0 -or $Hours.Count -or $Clock -or $Dusk29 -ge 0 -or $Dusk29Sun -ge 0) -and ($Label -replace '[^A-Za-z0-9]+', '_') -eq $refTag) { "-Structures, -PlacesFrom, -WildsOnly, -Hide, -Only, -Trace, -Quality27, -Hours, -Clock, -Dusk29 and -Dusk29Sun need a -Label of their own (the reference's label replaces the reference the later runs replay)"; exit 1 }
# (the package's build: a Shipping one has a claude_ue5-Win64-Shipping.exe; the GPU's passes and the trace need a Development one)
$shipping = Test-Path (Join-Path $Out "Windows\claude_ue5\Binaries\Win64\claude_ue5-Win64-Shipping.exe")
"package at $Out : $(if ($shipping) { 'Shipping (no GPU passes, no trace)' } else { 'not Shipping (Development or Test)' })"
if ($Trace -and $shipping) { "-Trace needs a Development package (a Shipping build has no trace): package_mistward.ps1 -Config Development -Out <dir>"; exit 1 }
if ($Trace) { $WildsOnly = $true; if (-not $Only) { $Only = "square:Brokenspire:12,square:Heaven:12,square:Graymourne:12" } }
if ($Only -and -not $Halls) { $WildsOnly = $true }
if ($PlacesFrom) {
    if (-not [IO.Path]::IsPathRooted($PlacesFrom)) { $PlacesFrom = Join-Path (Get-Location).Path $PlacesFrom }
    if (-not (Test-Path $PlacesFrom)) { "no places file at $PlacesFrom"; exit 1 }
}
$exe = "$Out\Windows\claude_ue5.exe"
if (-not (Test-Path $exe)) { "no package at $exe"; exit 1 }
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices;
public static class RDPerfWin {
    [DllImport("user32.dll")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c);
    [DllImport("user32.dll")] public static extern int GetSystemMetrics(int i);
}
'@
if ($Res.Count -eq 0) {
    # (the desktop's own pixels, aware of the screen's scaling: unaware, a 200 % screen reads half its size)
    [void][RDPerfWin]::SetThreadDpiAwarenessContext([IntPtr](-4))
    $desk = "{0}x{1}" -f [RDPerfWin]::GetSystemMetrics(0), [RDPerfWin]::GetSystemMetrics(1)
    $Res = @($desk)
}
$Res = @($Res | ForEach-Object { $_ -split "," })
# (the runs travel and autosave, and set the resolution: the player's settings and saves are kept and put back, as package_mistward.ps1 does)
$gus = @((Join-Path $env:LOCALAPPDATA "claude_ue5\Saved\Config\Windows\GameUserSettings.ini"), (Join-Path $Out "Windows\claude_ue5\Saved\Config\Windows\GameUserSettings.ini"))
$saveDirs = @((Join-Path $env:LOCALAPPDATA "claude_ue5\Saved\SaveGames"), (Join-Path $Out "Windows\claude_ue5\Saved\SaveGames"))
$savesKept = Join-Path $env:TEMP "rd_perf_saves_kept"
# (the settings are kept in the same folder as the saves (PR #111's review): a run stopped before it put them back leaves both there, and
#  the next run takes them as the player's, not the stopped run's)
$kept = @{}
if (Test-Path $savesKept) { "the player's saves and settings kept by a run that was stopped: put back from $savesKept at the end" }
else {
    New-Item -ItemType Directory -Force $savesKept | Out-Null
    for ($i = 0; $i -lt $saveDirs.Count; $i++) { if (Test-Path $saveDirs[$i]) { Copy-Item $saveDirs[$i] (Join-Path $savesKept "$i") -Recurse } }
    for ($i = 0; $i -lt $gus.Count; $i++) { if (Test-Path $gus[$i]) { Copy-Item $gus[$i] (Join-Path $savesKept "gus$i.ini") } else { Set-Content -Path (Join-Path $savesKept "gus$i.none") -Value "" } }
}
# (a kept folder the older script left (saves only, no gus<i> file): the settings now in place are the player's (PR #112's review: read as
#  none, the player's settings file would have been deleted at the end))
for ($i = 0; $i -lt $gus.Count; $i++) {
    $k = Join-Path $savesKept "gus$i.ini"; $none = Join-Path $savesKept "gus$i.none"
    $kept[$gus[$i]] = if (Test-Path $k) { , [byte[]][IO.File]::ReadAllBytes($k) } elseif (Test-Path $none) { $null } elseif (Test-Path $gus[$i]) { , [byte[]][IO.File]::ReadAllBytes($gus[$i]) } else { $null }
}
$bin = (Join-Path $Out "Windows\claude_ue5\Binaries\Win64").ToLower()
$files = @()
$bad = 0
$smi = $null; $gpuCsv = $null
try {
    if ($GpuLog) {
        $nv = Get-Command nvidia-smi -ErrorAction SilentlyContinue
        if (-not $nv) { "-GpuLog: no nvidia-smi on the path, no GPU log" }
        else {
            $gpuCsv = Join-Path $Out "perf30_gpu\$(($Label -replace '[^A-Za-z0-9]+', '_'))_$($Res -join '_').csv"
            New-Item -ItemType Directory -Force (Split-Path $gpuCsv) | Out-Null
            if (Test-Path $gpuCsv) { Remove-Item $gpuCsv -Force }
            $smi = Start-Process $nv.Source -ArgumentList @('--query-gpu=timestamp,memory.used,memory.total,power.draw,clocks.sm,clocks.mem,temperature.gpu,utilization.gpu,clocks_event_reasons.active,pstate', '--format=csv,noheader,nounits', '-l', '2', '-f', "`"$gpuCsv`"") -WindowStyle Hidden -PassThru
            "GPU log (nvidia-smi pid $($smi.Id)) into $gpuCsv"
        }
    }
    foreach ($r in $Res) {
        $w, $h = $r -split "x"
        $file = Join-Path $env:TEMP "rd_perf_$r.txt"
        if (Test-Path $file) { Remove-Item $file -Force }
        $shots = Join-Path $env:TEMP "rd_perf_$($r)_shots"
        if (Test-Path $shots) { Remove-Item $shots -Recurse -Force }
        # (BEFORE's places at this resolution, replayed by the later runs)
        $tag = $Label -replace '[^A-Za-z0-9]+', '_'
        # (2026-12-23: held in a variable named as the parameter but for a letter's case, which PowerShell takes as one and the same, BEFORE's
        #  file was written over -PlacesFrom's and every run ever made with it stood at BEFORE's places)
        $replayFile = if ($PlacesFrom) { $PlacesFrom } else { Join-Path $repo "claude_ue5\SourceArt\perf16\perf_BEFORE_LIST16_changes_$r.txt" }
        $replay = if ($tag -ne $refTag -and (Test-Path $replayFile)) { @("-RDPerfPlaces=`"$replayFile`"") } else { @() }
        $mode = if ($Structures) { @("-RDStructures=$Structures") } else { @() }
        if ($Upscaler -ge 0) { $mode = @($mode) + @("-RDUpscaler=$Upscaler") }
        if ($Crowd -ge 0) { $mode = @($mode) + @("-RDCrowd=$Crowd") }
        # (the list of 2026-12-11, PR 1: the light lowered where it costs most, or not)
        if ($Quality27 -ge 0) { $mode = @($mode) + @("-RDQuality27=$Quality27") }
        if ($SquareDynRes -ge 0) { $mode = @($mode) + @("-RDSquareDynRes=$SquareDynRes") }
        # (the list of 2026-12-17, PR 9: the squares and streets by the hour, the clock running, the dusk's rule)
        if ($Hours.Count) { $mode = @($mode) + @("-RDPerfHours=$((@($Hours | ForEach-Object { $_ -split ',' }) | ForEach-Object { $_.Trim() } | Where-Object { $_ }) -join ',')") }
        if ($Clock) { $mode = @($mode) + @("-RDPerfClock29") }
        if ($Dusk29 -ge 0) { $mode = @($mode) + @("-RDDusk29=$Dusk29") }
        if ($Dusk29Sun -ge 0) { $mode = @($mode) + @("-RDDusk29Sun=$Dusk29Sun") }
        # (the list of 2026-12-19, PR 8: switches set as the game starts)
        if ($Cvars) { $mode = @($mode) + @("-RDCvars=`"$($Cvars -replace '\s', '')`"") }
        if ($ExecCmds) { $mode = @($mode) + @("-ExecCmds=`"$ExecCmds`"") }
        # (the list of 2026-12-07, PR 1: who is drawn, which places, the profile's switches, the trace's folder)
        if ($Hide) { $mode = @($mode) + @("-RDHide25=$($Hide -replace '\s', '')") }
        if ($Only) { $mode = @($mode) + @("-RDPerfOnly=$($Only -replace '\s', '')") }
        if ($NoProfile) { $mode = @($mode) + @("-RDNoProfile25") }
        if ($GpuCaptures -ge 0) { $mode = @($mode) + @("-RDProfileGpu25=$GpuCaptures") }
        if ($Trace) {
            $traces = Join-Path $Out "perf25_traces\$($tag)_$r"
            if (Test-Path $traces) { Remove-Item $traces -Recurse -Force }
            New-Item -ItemType Directory -Force $traces | Out-Null
            $mode = @($mode) + @("-RDTrace25=`"$traces`"")
        }
        # (the wilds' level (the cities and biomes), then the castle's and Heaven's fortress's first hall: the same file, one after the other)
        # (a list of argument lists: an if-expression unrolled @(, @()) into nothing, and the runs ran no leg)
        $legs = New-Object System.Collections.ArrayList; [void]$legs.Add([string[]]@())
        if (-not $WildsOnly) { [void]$legs.Add([string[]]@("-RDTownGo=castle")); [void]$legs.Add([string[]]@("-RDTownGo=dungeon:heaven", "-RDAllKeys")) }
        foreach ($leg in $legs) {
            $t0 = Get-Date
            $before = if (Test-Path $file) { @(Get-Content $file).Count } else { 0 }
            $l = Start-Process -FilePath $exe -ArgumentList (@("-RDStartHero=Warrior", "-RDPerf=$file", "-ResX=$w", "-ResY=$h", "-fullscreen", "-nosound") + $replay + $mode + $leg) -PassThru
            $p = $null
            for ($s = 0; $s -lt 30 -and -not $p; $s++) { Start-Sleep 1; $p = Get-Process "claude_ue5*" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.ToLower().StartsWith($bin) -and $_.StartTime -ge $t0.AddSeconds(-1) } | Select-Object -First 1 }
            # (at most 4 hours for the wilds' leg: 82 places of about 1.5 minutes each and the slow first loads; 15 minutes a hall)
            $limit = if ($leg.Count) { 900 } else { 14400 }
            if ($p) { for ($s = 0; $s -lt $limit -and -not $p.HasExited; $s += 10) { Start-Sleep 10; if ((Test-Path $file) -and @(Get-Content $file | Select-Object -Skip $before | Where-Object { $_ -eq 'perf|done' }).Count) { break } } }
            Start-Sleep 5
            foreach ($q in @($p, $l)) { if ($q -and -not $q.HasExited) { Stop-Process -Id $q.Id -Force -Confirm:$false } }
            Start-Sleep 3
        }
        $lines = if (Test-Path $file) { @(Get-Content $file -Encoding UTF8) } else { @() }
        $dones = @($lines | Where-Object { $_ -eq "perf|done" }).Count
        "PERF $r : {0} lines, {1} of {2} legs done" -f $lines.Count, $dones, $legs.Count
        $lines | Where-Object { $_ -like "perf|*" -or $_ -like "cvars30|*" } | ForEach-Object { "    $_" }
        if ($dones -lt $legs.Count) { $bad++ }
        if ($lines.Count) {
            $keep = Join-Path $repo "claude_ue5\SourceArt\perf16\perf_$($tag)_$r.txt"; New-Item -ItemType Directory -Force (Split-Path $keep) | Out-Null; Copy-Item $file $keep -Force; $files += $keep
            # (the pictures stay out of the repository: kept beside the package)
            $pk = Join-Path $Out "perf16_shots\$($tag)_$r"; if (Test-Path $shots) { New-Item -ItemType Directory -Force $pk | Out-Null; Copy-Item "$shots\*" $pk -Force; "    pictures: $pk" }
            # (the list of 2026-12-07, PR 1: the profile's lines counted; the traces kept beside the package, out of the repository)
            if ($Quality27 -ge 0) {
                $q = @($lines | Where-Object { $_ -like "q27|*" })
                "    quality27={0} (-RDQuality27): {1} places' q27 lines, {2} measured with the groups lowered" -f $Quality27, $q.Count, @($q | Where-Object { ($_ -split '\|')[5] -eq '1' }).Count
                foreach ($c in @($lines | Where-Object { $_ -like "q27change|*" })) {
                    $f = $c -split '\|'
                    if ($f.Count -lt 19) { continue }
                    "      change {0} at {1} ({2} {3}{4}{5}): call {6} ms, frames before max {7} mean {8} ms, after max {9} ms: hitch {10:N1} ms" -f $f[4], $f[2], $f[6], $f[7],
                        $(if ($f[11] -eq '1') { ', under the cover' } else { '' }), $(if ($f[18] -eq '1') { ', a step' } else { '' }), $f[10], $f[12], $f[13], $f[14], ([double]$f[14] - [double]$f[13])
                }
            }
            # (the list of 2026-12-17, PR 9: the sun and the clutter over each town place's measure)
            foreach ($c in @($lines | Where-Object { $_ -like "dusk29|*" })) {
                $f = $c -split '\|'
                if ($f.Count -lt 13) { continue }
                "    dusk29 {0} {1} {2}:00 rd.Dusk29 {3} sun mode {4} clock {5}: sun {6} deg (casting {7}), {9} turns in {8} frames, {10} frames held uncached, clutter static {11}" -f $f[1], $f[2], $f[3], $f[4], $f[5], $f[6], $f[7], $f[8], $f[9], $f[10], $f[11], $f[12]
            }
            "    cpu25 lines: {0}, gpu25 lines: {1}, gpu25 pass lines: {2}" -f @($lines | Where-Object { $_ -like "cpu25|*" }).Count, @($lines | Where-Object { $_ -like "gpu25|*" }).Count, @($lines | Where-Object { $_ -match '^gpu25\|[^|]*\|[^|]*\|[^|]*\|(base_nanite|shadows|lumen)\|' }).Count
            if ($Trace) { "    traces: $traces"; Get-ChildItem $traces -Filter *.utrace -ErrorAction SilentlyContinue | ForEach-Object { "      {0} ({1:N0} MB)" -f $_.Name, ($_.Length / 1MB) } }
        }
    }
}
finally {
    # (the GPU's log stopped by its own id, then read: the busy samples, their throttle reasons, the slow spells by time)
    if ($smi -and -not $smi.HasExited) { Stop-Process -Id $smi.Id -Force -Confirm:$false }
    if ($gpuCsv -and (Test-Path $gpuCsv)) {
        $gs = @(Get-Content $gpuCsv | ForEach-Object { $c = $_ -split ',\s*'; if ($c.Count -ge 10) { [pscustomobject]@{ t = $c[0]; mem = [double]$c[1]; tot = [double]$c[2]; pw = [double]$c[3]; sm = [double]$c[4]; temp = [double]$c[6]; util = [double]$c[7]; why = $c[8] } } })
        $busy = @($gs | Where-Object { $_.util -ge 50 })
        if ($busy.Count) {
            $peak = ($busy | Measure-Object pw -Maximum).Maximum
            # (a spell lasts: five samples or more in a row (10 s); a single low sample is a load between places)
            $spells = New-Object System.Collections.ArrayList; $run = @()
            foreach ($x in $gs + @($null)) {
                if ($x -and $x.util -ge 90 -and $x.pw -lt 0.7 * $peak) { $run += $x; continue }
                if ($run.Count -ge 5) { [void]$spells.Add(@($run)) }
                $run = @()
            }
            "GPU log: {0} samples, {1} busy; power mean {2:N0} W (peak {3:N0}), SM clock mean {4:N0} MHz (least {5:N0}), video memory most {6:N0} of {7:N0} MiB, hottest {8:N0} C" -f $gs.Count, $busy.Count,
                ($busy | Measure-Object pw -Average).Average, $peak, ($busy | Measure-Object sm -Average).Average, ($busy | Measure-Object sm -Minimum).Minimum, ($busy | Measure-Object mem -Maximum).Maximum, $busy[0].tot, ($busy | Measure-Object temp -Maximum).Maximum
            foreach ($w in @($busy | Group-Object why | Sort-Object Count -Descending)) { "    throttle reasons {0}: {1} samples" -f $w.Name, $w.Count }
            "    slow spells (90 % busy or more under 70 % of the peak power for 10 s or more): {0}" -f $spells.Count
            foreach ($sp in $spells) { "      {0} to {1}: {2} samples, power mean {3:N0} W, SM {4:N0} MHz, video memory {5:N0} MiB" -f $sp[0].t, $sp[-1].t, $sp.Count, ($sp | Measure-Object pw -Average).Average, ($sp | Measure-Object sm -Average).Average, ($sp | Measure-Object mem -Average).Average }
        } else { "GPU log: $($gs.Count) samples, none busy" }
    }
    foreach ($g in $gus) { if ($null -ne $kept[$g]) { [IO.File]::WriteAllBytes($g, $kept[$g]) } elseif (Test-Path $g) { Remove-Item $g -Force } }
    for ($i = 0; $i -lt $saveDirs.Count; $i++) { $k = Join-Path $savesKept "$i"; if (Test-Path $saveDirs[$i]) { Remove-Item $saveDirs[$i] -Recurse -Force }; if (Test-Path $k) { Copy-Item $k $saveDirs[$i] -Recurse } }
    Remove-Item $savesKept -Recurse -Force
    "the game's settings and saves put back as they were"
}
if (-not $NoDoc -and $files.Count) { & $Py "$repo\pipeline\blender_numpy\perf_doc.py" "$repo\docs\performance.md" $Label @files }
if ($bad) { exit 1 }
exit 0
