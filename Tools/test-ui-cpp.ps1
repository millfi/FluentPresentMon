[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('Backdrop', 'Shell', 'Overlay')]
    [string]$Suite,

    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',

    [string]$HostExecutable,
    [string]$UiExecutable,
    [string]$PresenterExecutable,
    [string]$KernelExecutable,
    [string]$ApiDll,
    [switch]$UseInstalledService,
    [string]$ReportDirectory,

    [ValidateRange(1, 300)]
    [int]$TimeoutSeconds
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Assert-SmokeReport {
    param(
        [Parameter(Mandatory = $true)][string]$Path,
        [Parameter(Mandatory = $true)][string]$ExpectedRunId,
        [Parameter(Mandatory = $true)][DateTime]$NotBeforeUtc,
        [Parameter(Mandatory = $true)][string[]]$ExpectedSteps,
        [Parameter(Mandatory = $true)][string]$Label
    )

    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        throw "$Label smoke report is missing: $Path"
    }
    if ((Get-Item -LiteralPath $Path).LastWriteTimeUtc -lt $NotBeforeUtc) {
        throw "$Label smoke report is stale: $Path"
    }
    try {
        $report = Get-Content -LiteralPath $Path -Raw | ConvertFrom-Json
    }
    catch {
        throw "$Label smoke report is malformed JSON: $Path"
    }

    $expectedProperties = @('runId', 'complete', 'steps', 'failure')
    $actualProperties = @($report.PSObject.Properties.Name)
    if ($actualProperties.Count -ne $expectedProperties.Count -or (Compare-Object $expectedProperties $actualProperties)) {
        throw "$Label smoke report has an unexpected schema: $Path"
    }
    if ($report.runId -isnot [string] -or $report.runId -cne $ExpectedRunId) {
        throw "$Label smoke report run ID does not match: $Path"
    }
    if ($report.complete -isnot [bool] -or -not $report.complete) {
        throw "$Label smoke report is incomplete: $Path"
    }
    if ($report.failure -isnot [string] -or $report.failure.Length -ne 0) {
        throw "$Label smoke report reported a failure: $Path"
    }

    $actualSteps = @($report.steps)
    if ($actualSteps.Count -ne $ExpectedSteps.Count) {
        throw "$Label smoke report has unexpected steps: $Path"
    }
    for ($index = 0; $index -lt $ExpectedSteps.Count; ++$index) {
        if ($actualSteps[$index] -isnot [string] -or $actualSteps[$index] -cne $ExpectedSteps[$index]) {
            throw "$Label smoke report has unexpected steps: $Path"
        }
    }
}

function Resolve-RequiredFile([string]$Path, [string]$Label) {
    $resolved = [IO.Path]::GetFullPath($Path)
    if (-not (Test-Path -LiteralPath $resolved -PathType Leaf)) {
        throw "$Label is missing: $resolved"
    }
    return $resolved
}

$repoRoot = Split-Path $PSScriptRoot -Parent
$runId = [Guid]::NewGuid().ToString('N')

switch ($Suite) {
    'Backdrop' {
        if (-not $PSBoundParameters.ContainsKey('TimeoutSeconds')) { $TimeoutSeconds = 45 }
        if (-not $UiExecutable) { $UiExecutable = Join-Path $repoRoot "build\$Configuration\ui\PresentMonUI.exe" }
        if (-not $ReportDirectory) { $ReportDirectory = Join-Path $repoRoot "build\$Configuration\ui-smoke" }
        $resolvedUi = Resolve-RequiredFile $UiExecutable 'Native UI executable'
        $resolvedReportDir = [IO.Path]::GetFullPath($ReportDirectory)
        $null = [IO.Directory]::CreateDirectory($resolvedReportDir)
        $reportPath = Join-Path $resolvedReportDir "native-ui-smoke-$runId.json"
        if (Test-Path -LiteralPath $reportPath) { throw "Refusing to reuse existing smoke report: $reportPath" }

        $startedUtc = [DateTime]::UtcNow
        $arguments = @('--native-smoke-test', '--smoke-report', ('"{0}"' -f $reportPath), '--smoke-run-id', $runId)
        $process = Start-Process -FilePath $resolvedUi -ArgumentList $arguments -WorkingDirectory (Split-Path $resolvedUi -Parent) -WindowStyle Hidden -PassThru
        if (-not $process.WaitForExit($TimeoutSeconds * 1000)) {
            if (-not $process.HasExited) {
                Stop-Process -Id $process.Id -Force
                $process.WaitForExit(5000) | Out-Null
            }
            throw "Native UI smoke test timed out after $TimeoutSeconds seconds."
        }
        if ($process.ExitCode -ne 0) {
            throw "Native UI smoke test exited with code $($process.ExitCode)."
        }

        $expectedSteps = @('activate') + @(0..2 | ForEach-Object {
            'theme-light', 'theme-dark', 'theme-default', 'theme-light', 'theme-dark', 'minimize', 'restore', 'reconnect'
        }) + @('close')
        Assert-SmokeReport -Path $reportPath -ExpectedRunId $runId -NotBeforeUtc $startedUtc -ExpectedSteps $expectedSteps -Label 'Native UI'
        Write-Host "Native UI smoke test passed: $reportPath"
    }
    'Shell' {
        if (-not $PSBoundParameters.ContainsKey('TimeoutSeconds')) { $TimeoutSeconds = 60 }
        if (-not $HostExecutable) { $HostExecutable = Join-Path $repoRoot "build\$Configuration\ui-tests\PresentMonUI.ShellSmokeHost.exe" }
        if (-not $UiExecutable) { $UiExecutable = Join-Path $repoRoot "build\$Configuration\ui\PresentMonUI.exe" }
        if (-not $ReportDirectory) { $ReportDirectory = Join-Path $repoRoot "build\$Configuration\ui-shell-smoke" }
        $resolvedHost = Resolve-RequiredFile $HostExecutable 'Native shell smoke host'
        $resolvedUi = Resolve-RequiredFile $UiExecutable 'Native UI executable'
        $resolvedReportDir = [IO.Path]::GetFullPath($ReportDirectory)
        $null = [IO.Directory]::CreateDirectory($resolvedReportDir)
        $reportPath = Join-Path $resolvedReportDir "native-ui-shell-smoke-$runId.json"
        $dataDirectory = Join-Path $resolvedReportDir "data-$runId"
        if (Test-Path -LiteralPath $reportPath) { throw "Refusing to reuse existing shell smoke report: $reportPath" }

        $startedUtc = [DateTime]::UtcNow
        & $resolvedHost $resolvedUi $reportPath $dataDirectory $runId $TimeoutSeconds
        if ($LASTEXITCODE -ne 0) {
            throw "Native shell smoke host exited with code $LASTEXITCODE."
        }

        $expectedSteps = @('shell-navigation-edit-autosave', 'shell-close')
        Assert-SmokeReport -Path $reportPath -ExpectedRunId $runId -NotBeforeUtc $startedUtc -ExpectedSteps $expectedSteps -Label 'Native shell'
        Write-Host "Native shell smoke test passed: $reportPath"
    }
    'Overlay' {
        if (-not $PSBoundParameters.ContainsKey('TimeoutSeconds')) { $TimeoutSeconds = 90 }
        if (-not $HostExecutable) { $HostExecutable = Join-Path $repoRoot "build\$Configuration\ui-tests\PresentMonUI.OverlaySmokeHost.exe" }
        if (-not $PresenterExecutable) { $PresenterExecutable = Join-Path $repoRoot 'Tools\PresentBench.exe' }
        if (-not $KernelExecutable) { $KernelExecutable = Join-Path $repoRoot "build\$Configuration\PresentMon.exe" }
        if (-not $ApiDll) { $ApiDll = Join-Path $repoRoot "build\$Configuration\PresentMonAPI2.dll" }
        if (-not $ReportDirectory) { $ReportDirectory = Join-Path $repoRoot "build\$Configuration\ui-overlay-smoke" }
        $resolvedHost = Resolve-RequiredFile $HostExecutable 'Native overlay smoke host'
        $resolvedPresenter = Resolve-RequiredFile $PresenterExecutable 'PresentBench executable'
        $resolvedKernel = Resolve-RequiredFile $KernelExecutable 'Kernel executable'
        $resolvedApiDll = Resolve-RequiredFile $ApiDll 'PresentMonAPI2 DLL'
        $resolvedReportDir = [IO.Path]::GetFullPath($ReportDirectory)
        $null = [IO.Directory]::CreateDirectory($resolvedReportDir)
        $reportPath = Join-Path $resolvedReportDir "native-ui-overlay-smoke-$runId.json"
        $dataDirectory = Join-Path $resolvedReportDir "data-$runId"
        if (Test-Path -LiteralPath $reportPath) { throw "Refusing to reuse existing overlay smoke report: $reportPath" }

        $startedUtc = [DateTime]::UtcNow
        $hostArguments = @($resolvedPresenter, $resolvedKernel, $resolvedApiDll, $reportPath, $dataDirectory, $runId, $TimeoutSeconds)
        if ($UseInstalledService) { $hostArguments += '--installed-service' }
        & $resolvedHost @hostArguments
        if ($LASTEXITCODE -ne 0) {
            throw "Native overlay smoke host exited with code $LASTEXITCODE."
        }

        $expectedSteps = @('presenter-started', 'kernel-connected', 'basic-spec-pushed', 'overlay-visible', 'overlay-stable', 'cleanup')
        Assert-SmokeReport -Path $reportPath -ExpectedRunId $runId -NotBeforeUtc $startedUtc -ExpectedSteps $expectedSteps -Label 'Native overlay'
        Write-Host "Native overlay smoke test passed: $reportPath"
    }
}
