# Runs the test suite of an already built tree (.\build.ps1 first) with the ctest bundled in
# Visual Studio. -Filter is a regular expression on test names (ctest -R).
param([string]$Filter, [string]$BuildDir)
$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "tools\find-tools.ps1")
$ctest = Join-Path (Find-VisualStudio) "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe"
if (-not (Test-Path $ctest)) { throw "ctest not found at $ctest. Add the 'C++ CMake tools for Windows' component to Visual Studio." }
$build = if ($BuildDir) { $BuildDir } else { Join-Path $PSScriptRoot "build" }
if (-not (Test-Path (Join-Path $build "CTestTestfile.cmake"))) { throw "No tests in $build. Run .\build.ps1 first." }
(Get-Process -Id $PID).PriorityClass = [System.Diagnostics.ProcessPriorityClass]::BelowNormal
$jobs = [Math]::Max(1, [Math]::Min(12, [Environment]::ProcessorCount - 2))
$select = if ($Filter) { "-R", $Filter } else { @() }
& $ctest --test-dir $build --parallel $jobs --timeout 60 --output-on-failure --no-tests=error @select
exit $LASTEXITCODE
