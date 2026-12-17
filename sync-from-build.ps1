# Copies PSO2-Nova's source from the build folder (two levels up) into this repository, so a commit is a restore point.
# Left out: the game data, saves and builds (NovaData), the game files (Required Files), your own songs (Music), the release ZIPs (Build History), this GitHub folder, the bundled
# Python and toolchain and FFmpeg (they come from the upstream release), and the launcher Setup builds.
$build = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$keep = @('.git', 'NovaData', 'Required Files', 'GitHub', '__pycache__', (Join-Path $build 'Music'), (Join-Path $build 'Build History'), (Join-Path $build 'engine\python'), (Join-Path $build 'engine\toolchain'))
$skip = @('Phantasy Star Nova.exe', 'portable.txt', 'ffmpeg.exe', 'ffmpeg-*.tar.xz', '*.pyc', '.gitattributes', '.gitignore', 'sync-from-build.ps1', 'BUILDING.md')
robocopy $build $PSScriptRoot /MIR /XJ /XD $keep /XF $skip /NFL /NDL /NJH /NJS /NP | Out-Null
if ($LASTEXITCODE -ge 8) { throw "robocopy failed ($LASTEXITCODE)" }