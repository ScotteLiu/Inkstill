[CmdletBinding()]
param(
    [string]$Executable = 'native\build-msvc\package\Inkstill\bin\Inkstill.exe',
    [int]$SampleSeconds = 2
)

$ErrorActionPreference = 'Stop'

$repositoryRoot = (Resolve-Path (Split-Path -Parent $PSScriptRoot)).Path
$resolvedExecutable = (Resolve-Path (Join-Path $repositoryRoot $Executable)).Path
$buildRoot = (Resolve-Path (Join-Path $repositoryRoot 'native\build-msvc')).Path
$metricPath = Join-Path $buildRoot 'first-frame-ms.txt'

if (-not $resolvedExecutable.StartsWith($repositoryRoot, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Refusing to benchmark an executable outside this repository.'
}
if (Test-Path -LiteralPath $metricPath) {
    Remove-Item -LiteralPath $metricPath -Force
}

$process = Start-Process `
    -FilePath $resolvedExecutable `
    -ArgumentList @('--benchmark-ready-file', $metricPath) `
    -WorkingDirectory (Split-Path $resolvedExecutable) `
    -PassThru

try {
    $deadline = [DateTime]::UtcNow.AddSeconds(10)
    while (-not (Test-Path -LiteralPath $metricPath) -and [DateTime]::UtcNow -lt $deadline) {
        Start-Sleep -Milliseconds 20
        $process.Refresh()
        if ($process.HasExited) {
            throw "Inkstill exited during startup with code $($process.ExitCode)."
        }
    }
    if (-not (Test-Path -LiteralPath $metricPath)) {
        throw 'Inkstill did not report its first frame within 10 seconds.'
    }

    Start-Sleep -Seconds $SampleSeconds
    $process.Refresh()
    $cpuStart = $process.TotalProcessorTime.TotalMilliseconds
    $workingSet = $process.WorkingSet64
    Start-Sleep -Seconds $SampleSeconds
    $process.Refresh()
    $cpuEnd = $process.TotalProcessorTime.TotalMilliseconds

    [pscustomobject]@{
        FirstFrameMs = [int](Get-Content -LiteralPath $metricPath -Raw)
        WorkingSetMB = [math]::Round($workingSet / 1MB, 2)
        IdleCpuPercent = [math]::Round((($cpuEnd - $cpuStart) / ($SampleSeconds * 1000)) * 100, 2)
    }
}
finally {
    if (-not $process.HasExited) {
        Stop-Process -Id $process.Id
    }
}
