# The heroes' viewer exported from the editor (922_hero_viewer.py), safe against the 5.9 glTF exporter's crashes (2026-12-19):
#   1. mistward_castle opened and its generator read (922 --collect: each hero's weapons_src.json and check.json);
#   2. the empty map rl_scratch opened and everything exported (922 --cooked <the cook's ReferencedSet.txt> --weapons): a run that
#      took the editor down is started again (the editor relaunched by the plugin's editor.ps1), each run keeping what is written
#      and leaving the mesh that crashed unbaked, until 922 prints its line.
# Then: python pipeline\blender_numpy\hero_viewer.py <Out> <site dir>, and pipeline\blender_numpy\hero_viewer_serve.py <site dir>.
# Args: -Out <export dir> (renders\HeroViewer\export), -Tries <runs> (30), -SkipCollect (the weapons already read).
param([string]$Out = "", [int]$Tries = 30, [switch]$SkipCollect)
$ErrorActionPreference = "Continue"
$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo
$ed = Join-Path $repo 'plugins\ue5-game-workflow\skills\editor-session\scripts\editor.ps1'
if (-not $Out) { $Out = Join-Path $repo 'renders\HeroViewer\export' }
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$cooked = Join-Path $repo 'claude_ue5\Saved\Cooked\Windows\claude_ue5\Metadata\ReferencedSet.txt'
if (-not (Test-Path $cooked)) { "no cook's ReferencedSet.txt at ${cooked}: package the game first"; exit 1 }
$py = if ($env:UE_PY) { $env:UE_PY } else { 'python' }

function Use-Editor {
    if (-not (Get-Process UnrealEditor -ErrorAction SilentlyContinue)) { & $ed launch | Out-Null }
    return [bool](Get-Process UnrealEditor -ErrorAction SilentlyContinue)
}
function Open-Map([string]$map) {
    & $py pipeline\blender_numpy\ue_exec.py -c "import unreal; unreal.SystemLibrary.execute_console_command(None, 'obj gc'); unreal.EditorLoadingAndSavingUtils.load_map('$map')" | Out-Null
}

if (-not $SkipCollect) {
    if (-not (Use-Editor)) { "the editor did not start"; exit 1 }
    Open-Map '/Game/RandomDungeon/Maps/mistward_castle'
    $r = & $py pipeline\blender_numpy\ue_exec.py pipeline\unreal\922_hero_viewer.py $Out --collect 2>&1 | Out-String
    $line = ($r -split "`n" | Where-Object { $_ -match '^922' }) -join "`n"
    if (-not $line) { "the weapons' read gave no result:"; $r; exit 1 }
    $line
}
for ($i = 1; $i -le $Tries; $i++) {
    if (-not (Use-Editor)) { "the editor did not start"; exit 1 }
    Open-Map '/Game/RandomLevel/Test/rl_scratch'
    Start-Sleep 10
    $r = & $py pipeline\blender_numpy\ue_exec.py pipeline\unreal\922_hero_viewer.py $Out --cooked $cooked --weapons 2>&1 | Out-String
    $line = ($r -split "`n" | Where-Object { $_ -match '^922' }) -join "`n"
    if ($line) { "run ${i}: done"; $line; exit 0 }
    $tr = Join-Path $Out 'weapons\_trying.txt'
    "run ${i}: no result (" + $(if (Test-Path $tr) { "the export of " + (Get-Content $tr) } else { "?" }) + "); weapons so far " + @(Get-ChildItem (Join-Path $Out 'weapons') -Filter *.glb -ErrorAction SilentlyContinue).Count
    Start-Sleep 20
}
"gave up after $Tries runs"; exit 1
