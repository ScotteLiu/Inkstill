[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [string]$QtRoot = 'C:\Qt\6.8.3\msvc2022_64',
    [string]$BuildDirectory = 'native\build-msvc'
)

$ErrorActionPreference = 'Stop'

$repositoryRoot = (Resolve-Path (Split-Path -Parent $PSScriptRoot)).Path
$resolvedBuildDirectory = (Resolve-Path (Join-Path $repositoryRoot $BuildDirectory)).Path
$packageRoot = Join-Path $resolvedBuildDirectory 'package'
$stagingDirectory = Join-Path $packageRoot 'Inkstill'
$archivePath = Join-Path $packageRoot "Inkstill-native-$Configuration-win-x64.zip"
$cmake = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'

if (-not (Test-Path -LiteralPath $cmake -PathType Leaf)) {
    throw "CMake was not found at $cmake"
}
if (-not (Test-Path -LiteralPath $QtRoot -PathType Container)) {
    throw "Qt was not found at $QtRoot"
}
if (-not $packageRoot.StartsWith($resolvedBuildDirectory, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Refusing to package outside the configured native build directory.'
}

if (Test-Path -LiteralPath $packageRoot) {
    Remove-Item -LiteralPath $packageRoot -Recurse -Force
}
New-Item -ItemType Directory -Path $stagingDirectory -Force | Out-Null

$env:PATH = "$(Join-Path $QtRoot 'bin');$env:PATH"
& $cmake --install $resolvedBuildDirectory --config $Configuration --prefix $stagingDirectory
if ($LASTEXITCODE -ne 0) {
    throw "Native install staging failed with exit code $LASTEXITCODE"
}

Compress-Archive -LiteralPath $stagingDirectory -DestinationPath $archivePath -CompressionLevel Optimal
Write-Output "Portable package: $archivePath"
