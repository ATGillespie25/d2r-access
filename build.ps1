# Configure + build the plugin with MSVC and Ninja. The CMake POST_BUILD step then deploys it
# into the game's d2rloader/plugins folder. The game folder is -GameDir, else the D2R_GAME_DIR
# environment variable, else found in Steam's libraries. -GameDir may be any folder, to stage a
# build without touching the install. -Release names the build the plugin speaks at start.
# -Jobs caps the compilers run at once, for several builds side by side. -Warm brings the test copies
# that are kept loaded up on this build, once it is done (docs/background/pool.md, "Warm copies").
param([string]$Config = "Release", [string]$BuildDir, [string]$GameDir, [string]$Release, [int]$Jobs, [switch]$Warm)
$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "tools\find-tools.ps1")
$vcvars = Join-Path (Find-VisualStudio) "VC\Auxiliary\Build\vcvars64.bat"
$game = Find-GameDir $GameDir
Write-Host "Game folder ($($game.Source)): $($game.Path)"
$exe = Join-Path $game.Path "D2R.exe"
if (Test-Path -LiteralPath $exe) {
	# The running game holds the plugin DLL open. An unreadable path (elevated game) counts too.
	# D2RLoader is checked too: it can be the process the game runs in.
	$dir = $game.Path.TrimEnd('\', '/')
	if (Get-Process D2R, D2RLoader -ErrorAction SilentlyContinue | Where-Object { -not $_.Path -or (Split-Path $_.Path) -eq $dir }) {
		Write-Host "The game is running from that folder. Close the game, then build again." -ForegroundColor Red
		exit 1
	}
}
# A staging folder is ours alone until the build in it is whole, so that no test picks up half of one
# (tools/background_run/copies.py). Windows removes the file however we end.
$building = $null
if (-not (Test-Path -LiteralPath $exe)) {
	New-Item -ItemType Directory -Force $game.Path | Out-Null
	$file = Join-Path $game.Path "d2r-access-building.lock"
	try { $building = [IO.FileStream]::new($file, "OpenOrCreate", "ReadWrite", "None", 1, [IO.FileOptions]::DeleteOnClose) }
	catch [IO.IOException] { Write-Host "Another build into $($game.Path) is under way." -ForegroundColor Red; exit 1 }
}
$root = $PSScriptRoot
$build = if ($BuildDir) { $BuildDir } else { Join-Path $root "build" }
$gameArg = "-DD2R_GAME_DIR=`"$($game.Path -replace '\\', '/')`""
$releaseArg = if ($Release) { "-DD2R_ACCESS_RELEASE=$Release" } else { "" }
# UTF-8 makes cl print /showIncludes the way CMake recorded its prefix; under the
# OEM code page the accented Spanish prefix differs and Ninja tracks no headers.
# Be gentle on the PC: child processes inherit the lower priority and a capped job count.
(Get-Process -Id $PID).PriorityClass = [System.Diagnostics.ProcessPriorityClass]::BelowNormal
$most = if ($Jobs) { $Jobs } else { [Math]::Max(1, [Environment]::ProcessorCount - 2) }
# vcvars64.bat calls vswhere by bare name and prints an error when it is not on PATH.
$path = $env:PATH
$env:PATH += ";${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer"
cmd /c "chcp 65001 >nul && `"$vcvars`" && cmake -S `"$root`" -B `"$build`" -G Ninja -DCMAKE_BUILD_TYPE=$Config $gameArg $releaseArg && cmake --build `"$build`" --parallel $most"
$code = $LASTEXITCODE
$env:PATH = $path
if ($building) { $building.Dispose() }
if ($Warm -and $code -eq 0) {
	# Whether that works says nothing of the build.
	python -B (Join-Path $root "tools\background_run\run.py") warm --build $game.Path
}
exit $code
