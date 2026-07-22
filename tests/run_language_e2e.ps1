param(
    [Parameter(Mandatory = $true)][string]$Terminal,
    [Parameter(Mandatory = $true)][ValidateSet('python', 'csharp')][string]$Client,
    [string]$Python,
    [string]$Dotnet,
    [string]$PythonScript,
    [string]$CSharpProject
)

$ErrorActionPreference = 'Stop'
$terminalProcess = Start-Process -FilePath $Terminal `
    -ArgumentList '--profile', 'clean', '--scene', 'c79', '--no-pipe-v2' `
    -WindowStyle Hidden -PassThru
try {
    Start-Sleep -Milliseconds 300
    if ($Client -eq 'python') {
        & $Python $PythonScript --e2e
    } else {
        & $Dotnet run --project $CSharpProject -- --e2e
    }
    if ($LASTEXITCODE -ne 0) {
        throw "$Client client exited with $LASTEXITCODE"
    }
    if (-not $terminalProcess.WaitForExit(5000)) {
        throw 'terminal did not accept v3 CLOSE within five seconds'
    }
    if ($terminalProcess.ExitCode -ne 0) {
        throw "terminal exited with $($terminalProcess.ExitCode)"
    }
} finally {
    if (-not $terminalProcess.HasExited) {
        Stop-Process -Id $terminalProcess.Id -Force
    }
}
