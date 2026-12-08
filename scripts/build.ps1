param(
    [ValidateSet('windows-debug', 'windows-relwithdebinfo', 'windows-release')]
    [string]$Preset = 'windows-relwithdebinfo',
    [string]$Target = ''
)

. "$PSScriptRoot\common.ps1"

$root = Get-ProjectRoot
Import-VcVars

Push-Location $root
try {
    $arguments = @('--build', '--preset', $Preset)
    if ($Target) {
        $arguments += @('--target', $Target)
    }
    cmake @arguments
    if ($LASTEXITCODE -ne 0) {
        throw "build failed with exit code $LASTEXITCODE"
    }
    Write-Host "Build finished ($Preset)." -ForegroundColor Green
} finally {
    Pop-Location
}
