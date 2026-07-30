[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [string]$QtRoot = 'C:\Qt\6.8.3\msvc2022_64',
    [string]$BuildDirectory = 'native\build-msvc'
)

$ErrorActionPreference = 'Stop'

$repositoryRoot = Split-Path -Parent $PSScriptRoot
$sourceDirectory = Join-Path $repositoryRoot 'native'
$resolvedBuildDirectory = Join-Path $repositoryRoot $BuildDirectory
$cmake = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'

if (-not (Test-Path -LiteralPath $cmake -PathType Leaf)) {
    throw "CMake was not found at $cmake"
}
if (-not (Test-Path -LiteralPath $QtRoot -PathType Container)) {
    throw "Qt was not found at $QtRoot"
}

& $cmake `
    -S $sourceDirectory `
    -B $resolvedBuildDirectory `
    -G 'Visual Studio 17 2022' `
    -A x64 `
    "-DCMAKE_PREFIX_PATH=$($QtRoot.Replace('\', '/'))"

if ($LASTEXITCODE -ne 0) {
    throw "CMake configuration failed with exit code $LASTEXITCODE"
}

& $cmake --build $resolvedBuildDirectory --config $Configuration --parallel
if ($LASTEXITCODE -ne 0) {
    throw "Native build failed with exit code $LASTEXITCODE"
}
