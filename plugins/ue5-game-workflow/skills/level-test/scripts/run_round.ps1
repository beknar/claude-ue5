# A round of editor work for claude-ue5: optionally build the C++ module (editor closed), relaunch, run stages, then test
# runs, each in a freshly restarted editor (play sessions hold GPU and committed memory), and write one summary line each.
#
#   run_round.ps1 -Tag a28 -Out <dir> [-NoBuild] -Stages "887_wilderness.py|data;975_clutter26.py|level" `
#                 -Runs "888|scrub18,lod16|a28w;884|town|a28t;868|fountain26|a28m;868c|cave16|a28c;868s|menu25|a28s"
#
# A run is "<kind>|<steps>|<tag>": 884 (brokenspire -Light), 888 (the wilds -Light), 868 (mistward_castle), 868c (caves), 868k (bunkers),
# 868s (mistward_castle_select). Each run's output is <Out>\<tag>.txt; <Out>\<Tag>_summary.txt gets its last line;
# <Out>\<Tag>_done.txt is written at the end ("done", or why it stopped). The records are
# claude_ue5\SourceArt\<area>\test_<tag>.json: read their `failed` lists.
# A run whose editor went away (its last line "EDITOR GONE": a crash) is run again in a restarted editor under the tag <tag>r, up to
# -Retry times (1 by default; 0 none): UE 5.9 Preview's Lumen mesh-card assertion stopped 15 runs of the wilds between 2026-12-14 and
# 2026-12-18 at random places, and each lost its whole run.
param([string]$Tag = "round", [Parameter(Mandatory = $true)][string]$Out, [string]$Stages = "", [string]$Runs = "",
      [switch]$NoBuild, [string]$Repo = "", [int]$Max884 = 9000, [int]$Max888 = 7200, [int]$Max868 = 3600, [int]$Retry = 1)
if (-not $Repo) { $Repo = (git rev-parse --show-toplevel 2>$null); if (-not $Repo) { $Repo = (Get-Location).Path } }
$Repo = (Resolve-Path $Repo).Path
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$ed = Join-Path $PSScriptRoot "..\..\editor-session\scripts\editor.ps1"
$py = if ($env:UE_PY) { $env:UE_PY } else { "python" }
Set-Location $Repo
function Finish([string]$why) { $why | Out-File -Encoding ascii "$Out\$($Tag)_done.txt"; exit $(if ($why -eq "done") { 0 } else { 1 }) }

if (-not $NoBuild) {
    & $ed build -Repo $Repo *> "$Out\$($Tag)_build.txt"
    if ($LASTEXITCODE -ne 0) { Finish "build failed (see $($Tag)_build.txt)" }
} else {
    if (-not (Get-Process UnrealEditor -ErrorAction SilentlyContinue)) {
        & $ed launch -Repo $Repo *> "$Out\$($Tag)_launch.txt"
        if ($LASTEXITCODE -ne 0) { Finish "the editor did not launch (see $($Tag)_launch.txt)" }
    }
}
$i = 0
foreach ($st in ($Stages -split ';' | Where-Object { $_ })) {
    $sc, $ar = $st -split '\|', 2
    $i++
    $al = @($ar -split ' ' | Where-Object { $_ })
    & $py pipeline\blender_numpy\ue_exec.py "pipeline\unreal\$sc" @al *> "$Out\$($Tag)_stage$i.txt"
    if ($LASTEXITCODE -ne 0) { Finish "stage $i ($st) failed (see $($Tag)_stage$i.txt)" }
}
foreach ($r in ($Runs -split ';' | Where-Object { $_ })) {
    $k, $steps, $t0 = $r -split '\|'
    $t = $t0
    for ($try = 0; $try -le $Retry; $try++) {
        if ($try -gt 0) { $t = $t0 + ("r" * $try) }
        & $ed restart -Repo $Repo *> "$Out\$($Tag)_relaunch_$t.txt"
        if ($LASTEXITCODE -ne 0) { Finish "the editor did not restart before $t" }
        Set-Location $Repo
        switch ($k) {
            '884' { & .\pipeline\unreal\884_brokenspire_test.ps1 $steps $t $Max884 -Light *> "$Out\$t.txt" }
            '888' { & .\pipeline\unreal\888_wilderness_test.ps1 $steps $t $Max888 -Light *> "$Out\$t.txt" }
            '868c' { & .\pipeline\unreal\868_mistward_test.ps1 $steps $t 5400 caves *> "$Out\$t.txt" }
            '868k' { & .\pipeline\unreal\868_mistward_test.ps1 $steps $t 5400 bunkers *> "$Out\$t.txt" }
            '868s' { & .\pipeline\unreal\868_mistward_test.ps1 $steps $t $Max868 mistward_castle_select *> "$Out\$t.txt" }
            default { & .\pipeline\unreal\868_mistward_test.ps1 $steps $t $Max868 mistward_castle *> "$Out\$t.txt" }
        }
        $last = Get-Content "$Out\$t.txt" -Tail 1
        "$t : " + $last | Out-File -Append -Encoding ascii "$Out\$($Tag)_summary.txt"
        # (a crash before the step is armed ends with another last line than EDITOR GONE (PIE did not start, arm failed): a run
        # leaves its editor open, so none left means it went away too. Not the crash folders: every play's handled ensures write one)
        $crashed = @(Get-Process UnrealEditor -ErrorAction SilentlyContinue).Count -eq 0
        if ($crashed -and "$last" -notmatch 'EDITOR GONE') { "$t : (no editor left after the run)" | Out-File -Append -Encoding ascii "$Out\$($Tag)_summary.txt" }
        if ("$last" -notmatch 'EDITOR GONE' -and -not $crashed) { break }
    }
}
Finish "done"
