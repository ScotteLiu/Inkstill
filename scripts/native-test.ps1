[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [string]$QtRoot = 'C:\Qt\6.8.3\msvc2022_64',
    [string]$BuildDirectory = 'native\build-msvc'
)

$ErrorActionPreference = 'Stop'

$repositoryRoot = Split-Path -Parent $PSScriptRoot
$resolvedBuildDirectory = Join-Path $repositoryRoot $BuildDirectory
$ctest = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe'

if (-not (Test-Path -LiteralPath $ctest -PathType Leaf)) {
    throw "CTest was not found at $ctest"
}
if (-not (Test-Path -LiteralPath $resolvedBuildDirectory -PathType Container)) {
    throw 'Build Inkstill Native before running its tests.'
}

$env:PATH = "$(Join-Path $QtRoot 'bin');$env:PATH"
& $ctest --test-dir $resolvedBuildDirectory -C $Configuration --output-on-failure
if ($LASTEXITCODE -ne 0) {
    throw "Native tests failed with exit code $LASTEXITCODE"
}
