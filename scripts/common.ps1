$ErrorActionPreference = 'Stop'

function Get-ProjectRoot {
    return (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
}

function Find-VcVars {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $candidates = @()

    if (Test-Path $vswhere) {
        $installPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($installPath) {
            $candidates += $installPath.Trim()
        }
    }

    $candidates += @(
        'C:\Program Files\Microsoft Visual Studio\2022\Community',
        'C:\Program Files\Microsoft Visual Studio\18\Community',
        'C:\Program Files\Microsoft Visual Studio\2022\Professional',
        'C:\Program Files\Microsoft Visual Studio\2022\Enterprise'
    )

    foreach ($candidate in $candidates) {
        $vcvars = Join-Path $candidate 'VC\Auxiliary\Build\vcvars64.bat'
        if (Test-Path $vcvars) {
            return $vcvars
        }
    }
    throw 'Visual Studio C++ build tools not found (vcvars64.bat is missing).'
}

function Import-VcVars {
    param([string]$VcVars = (Find-VcVars))

    $lines = & cmd.exe /c "`"$VcVars`" >nul 2>&1 && set"
    foreach ($line in $lines) {
        if ($line -match '^([^=]+)=(.*)$') {
            Set-Item -Path ('Env:' + $matches[1]) -Value $matches[2]
        }
    }
    Write-Host "MSVC environment loaded from $VcVars" -ForegroundColor DarkGray
}

function Get-PresetBuildDir {
    param([string]$Preset)
    return (Join-Path (Get-ProjectRoot) "build\$Preset")
}

function Get-AppPath {
    param([string]$Preset, [string]$App = 'animation_01')
    return (Join-Path (Get-PresetBuildDir $Preset) "bin\$App.exe")
}
