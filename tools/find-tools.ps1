# Shared by build.ps1 and test.ps1: finds Visual Studio and the game. Dot-source it.

# The newest Visual Studio (or Build Tools) with the C++ tools, as vswhere reports it.
function Find-VisualStudio {
	$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
	if (-not (Test-Path $vswhere)) { throw "vswhere.exe not found. Install Visual Studio or its Build Tools with the C++ workload." }
	$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
	if (-not $vs) { throw "No Visual Studio with the x64 C++ tools found. Add the 'Desktop development with C++' workload." }
	$vs
}

# The game folder: -GameDir, else D2R_GAME_DIR, else Steam's libraries. The first two are taken
# as given (they may be a staging folder without D2R.exe). Returns Path and Source.
function Find-GameDir([string]$GameDir) {
	$source = "-GameDir"
	if (-not $GameDir) { $GameDir = $env:D2R_GAME_DIR; $source = "D2R_GAME_DIR" }
	if ($GameDir) {
		$full = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($GameDir)
		return [pscustomobject]@{ Path = $full; Source = $source }
	}
	$found = Find-SteamGameDir
	if (-not $found) {
		throw "Diablo II: Resurrected not found in any Steam library. Pass -GameDir <folder> or set the D2R_GAME_DIR environment variable."
	}
	[pscustomobject]@{ Path = $found; Source = "Steam library" }
}

function Find-SteamGameDir {
	$appId = "2536520"
	$steam = (Get-ItemProperty "HKCU:\Software\Valve\Steam" -ErrorAction SilentlyContinue).SteamPath
	if (-not $steam) { $steam = (Get-ItemProperty "HKLM:\SOFTWARE\WOW6432Node\Valve\Steam" -ErrorAction SilentlyContinue).InstallPath }
	if (-not $steam) { return }
	$vdf = Join-Path $steam "steamapps\libraryfolders.vdf"
	if (-not (Test-Path $vdf)) { return }
	foreach ($line in Get-Content $vdf -Encoding UTF8) {
		if ($line -notmatch '^\s*"path"\s+"(.*)"') { continue }
		$apps = Join-Path ($Matches[1] -replace '\\\\', '\') "steamapps"
		# A library on a drive that is gone stays listed.
		$manifest = "$apps\appmanifest_$appId.acf"
		if (-not (Test-Path $manifest)) { continue }
		if ((Get-Content $manifest -Raw -Encoding UTF8) -notmatch '"installdir"\s+"([^"]+)"') { continue }
		$game = [IO.Path]::Combine($apps, "common", $Matches[1])
		if (Test-Path -LiteralPath "$game\D2R.exe") { return $game }
	}
}
