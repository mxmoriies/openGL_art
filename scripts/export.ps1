param(
    [ValidateSet('windows-debug', 'windows-relwithdebinfo', 'windows-release')]
    [string]$Preset = 'windows-release',
    [string]$App = 'animation_01',
    [string]$Output = 'export/animation_01.mp4',
    [double]$Duration = 20,
    [int]$Fps = 60,
    [string]$Resolution = '1920x1080',
    [switch]$KeepFrames,
    [switch]$Smoke
)

. "$PSScriptRoot\common.ps1"

$exe = Get-AppPath -Preset $Preset -App $App
if (-not (Test-Path $exe)) {
    throw "Executable not found: $exe. Run scripts\build.ps1 -Preset $Preset first."
}

if ($Resolution -notmatch '^(\d+)x(\d+)$') {
    throw "Resolution must look like 1920x1080 (got '$Resolution')."
}
$width = [int]$Matches[1]
$height = [int]$Matches[2]

$arguments = @('--out', $Output, '--width', $width, '--height', $height, '--fps', $Fps)
if ($Smoke) {
    $arguments += '--smoke'
} else {
    $arguments += @('--duration', $Duration)
}
if ($KeepFrames) {
    $arguments += '--keep-frames'
}

Write-Host "Exporting $App -> $Output ($width"x"$height, $Fps fps)" -ForegroundColor Cyan
& $exe @arguments
exit $LASTEXITCODE
