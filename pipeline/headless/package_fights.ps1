# Package the dungeons as a Linux game for the servers' headless fights (RD/RDFightSim.cpp, fight_jobs.py, ue_headless.py). Close the editor first.
#   - Development: a Shipping game drops a map named on its command line and writes no log; and the launcher's engine builds no dedicated server
#   - the maps named only (mistward_castle by default: every kind of monster and every item is on it), no menu, no town, no wilds
#   - NO SHADERS: these games run with -nullrhi and draw nothing, so Linux's shader formats are taken out for the cook (-Shaders puts them in).
#     A package without them cannot be played with a picture
#   - the cross compiler (Epic's v26 clang, unpacked, nothing installed): -Toolchain, or LINUX_MULTIARCH_ROOT
# DefaultEngine.ini is put back afterwards, whatever happens (a run killed from outside leaves it changed: git diff it).
#   - -Symbols puts the program's .sym beside it (some 160 MB): without it a call stack in a log is addresses only
# Args: [-Out <directory>] [-Maps <name,...>] [-Toolchain <directory>] [-Shaders] [-SkipCook] [-Symbols]
param([string]$Out = "", [string]$Maps = "mistward_castle", [string]$Toolchain = "E:\UnrealToolchains\v26_clang-20.1.8-rockylinux8", [switch]$Shaders, [switch]$SkipCook, [switch]$Symbols)
$KNOWN_BAD = 'LogAssetRegistry: Error: Package is unloadable: .*/Content/(Kitchen_Asset_Kit/|Favelas/Sequencers/(LS_)?OverViewLevelSequence\.uasset)'
$repo = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$ue = "E:\Program Files\Epic Games\UE_5.9"
if (-not $Out) { $Out = "$repo\builds\headless_linux" } elseif (-not [IO.Path]::IsPathRooted($Out)) { $Out = Join-Path (Get-Location).Path $Out }
if (Get-Process UnrealEditor* -ErrorAction SilentlyContinue) { "close the editor first"; exit 1 }
if (Test-Path $Toolchain) { $env:LINUX_MULTIARCH_ROOT = "$Toolchain\" }
if (-not $env:LINUX_MULTIARCH_ROOT -or -not (Test-Path "$env:LINUX_MULTIARCH_ROOT\x86_64-unknown-linux-gnu\bin\clang++.exe")) { "no Linux cross compiler at '$env:LINUX_MULTIARCH_ROOT'"; exit 1 }
# (a list without quotes comes as one name with spaces: cooked so, a package held the castle alone and every game of another map ended as it started)
$names = @($Maps -split "[,\s]+" | Where-Object { $_ }); $list = @($names | ForEach-Object { "/Game/RandomDungeon/Maps/$_" }); $first = $names[0]
foreach ($m in $names) { if (-not (Test-Path "$repo\claude_ue5\Content\RandomDungeon\Maps\$m.umap")) { "no such map: $m"; exit 1 } }
$ini = "$repo\claude_ue5\Config\DefaultEngine.ini"; $enc = New-Object Text.UTF8Encoding $false
$bytes = [IO.File]::ReadAllBytes($ini); $code = 1
try {
    $t = [IO.File]::ReadAllText($ini)
    $n = $t -replace '(?m)^GameDefaultMap=[^\r\n]*', "GameDefaultMap=$($list[0]).$first" -replace '(?m)^GlobalDefaultGameMode=[^\r\n]*', 'GlobalDefaultGameMode=/Script/claude_ue5.RDHeroGameMode'
    if ($n -eq $t) { "DefaultEngine.ini: no GameDefaultMap / GlobalDefaultGameMode to set"; exit 1 }
    if (-not $Shaders) { $m = $n -replace '(?m)^\+TargetedRHIs=SF_VULKAN_SM6', '!TargetedRHIs=ClearArray'; if ($m -eq $n) { "DefaultEngine.ini: no Linux shader format to take out"; exit 1 }; $n = $m }
    [IO.File]::WriteAllText($ini, $n, $enc); New-Item -ItemType Directory -Force $Out | Out-Null
    [string[]]$cook = if ($SkipCook) { "-skipcook" } else { "-cook", "-IgnoreCookErrors" }
    & "$ue\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$repo\claude_ue5\claude_ue5.uproject" -noP4 -utf8output -unattended -platform=Linux -clientconfig=Development `
        -build -nocompileeditor @cook "-map=$($list -join '+')" -stage -pak -iostore -compressed -nodebuginfo -archive "-archivedirectory=$Out" | Tee-Object -FilePath "$Out\package.log"
    $code = $LASTEXITCODE
}
finally { [IO.File]::WriteAllBytes($ini, $bytes) }
if ($code -ne 0) { "PACKAGE FAILED ($code)"; exit $code }
if (-not $SkipCook) {
    $log = Get-Content "$Out\package.log"; $at = ($log | Select-String "Warning/Error Summary" | Select-Object -Last 1).LineNumber
    $other = @(if ($at) { $log[$at..($log.Count - 1)] | Where-Object { $_ -match ': Error: ' -and $_ -notmatch $KNOWN_BAD } })
    if (-not ($log | Select-String "Packages Remain 0 ")) { "COOK FAILED: not every package was cooked"; exit 1 }
    $took = Get-Content "$repo\claude_ue5\Saved\Cooked\Linux\claude_ue5\Metadata\ReferencedSet.txt"   # (what the cook took, in small letters)
    foreach ($m in $names) { if ($took -notcontains "/game/randomdungeon/maps/$m") { "COOK FAILED: $m is not among what was cooked"; exit 1 } }
    if ($other.Count) { $other | Select-Object -First 20; "COOK FAILED: errors other than the known ones"; exit 1 }
}
if ($Symbols) { Copy-Item "$repo\claude_ue5\Binaries\Linux\claude_ue5.sym" "$Out\Linux\claude_ue5\Binaries\Linux\" -ErrorAction Stop }
$files = Get-ChildItem "$Out\Linux" -Recurse -File
"packaged: $Out\Linux ({0:N0} MB in {1} files)" -f (($files | Measure-Object Length -Sum).Sum / 1MB), $files.Count
exit 0
