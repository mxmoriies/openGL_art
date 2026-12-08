param(
    [ValidateSet('windows-debug', 'windows-relwithdebinfo', 'windows-release')]
    [string]$Preset = 'windows-relwithdebinfo',
    [string]$App = 'animation_01',
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$AppArgs = @()
)

. "$PSScriptRoot\common.ps1"

$exe = Get-AppPath -Preset $Preset -App $App
if (-not (Test-Path $exe)) {
    throw "Executable not found: $exe. Run scripts\build.ps1 first."
}

Write-Host "Running $exe" -ForegroundColor DarkGray
& $exe @AppArgs
exit $LASTEXITCODE
