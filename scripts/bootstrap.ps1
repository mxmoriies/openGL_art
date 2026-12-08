param(
    [ValidateSet('windows-debug', 'windows-relwithdebinfo', 'windows-release')]
    [string]$Preset = 'windows-relwithdebinfo'
)

. "$PSScriptRoot\common.ps1"

$root = Get-ProjectRoot
Import-VcVars

Push-Location $root
try {
    cmake --preset $Preset
    if ($LASTEXITCODE -ne 0) {
        throw "cmake configure failed with exit code $LASTEXITCODE"
    }
    Write-Host "Configured preset '$Preset'." -ForegroundColor Green
} finally {
    Pop-Location
}
