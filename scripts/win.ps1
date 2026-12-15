# Isolate engine output from the source tree on Windows.
[CmdletBinding()]
param(
    [switch]$Play,
    [switch]$Test,
    [string]$UeRoot,
    [string]$Blender,
    [string]$ScratchRoot,
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$GameArgs
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Quote-WinArg {
    param([string]$Value)
    if ($null -eq $Value -or $Value.Length -eq 0) {
        return '""'
    }
    if ($Value -notmatch '[\s"]') {
        return $Value
    }
    $escaped = $Value -replace '(\\*)"', '$1$1\"'
    $escaped = $escaped -replace '(\\+)$', '$1$1'
    return '"' + $escaped + '"'
}

function Join-WinArgs {
    param([string[]]$Values)
    $parts = @()
    foreach ($value in $Values) {
        $parts += (Quote-WinArg $value)
    }
    return ($parts -join ' ')
}

function Invoke-Checked {
    param(
        [string]$FilePath,
        [string[]]$Arguments,
        [string]$StepName
    )
    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$StepName failed with exit code $LASTEXITCODE."
    }
}

function Resolve-BlenderPath {
    param([string]$ExplicitPath)
    if ($ExplicitPath) {
        return $ExplicitPath
    }
    if ($env:BLENDER) {
        return $env:BLENDER
    }
    $cmd = Get-Command blender -ErrorAction SilentlyContinue
    if ($null -ne $cmd -and $cmd.Source) {
        return $cmd.Source
    }
    $preferred = 'C:\Program Files\Blender Foundation\Blender 5.2\blender.exe'
    if (Test-Path -LiteralPath $preferred) {
        return $preferred
    }
    $foundation = 'C:\Program Files\Blender Foundation'
    if (Test-Path -LiteralPath $foundation) {
        $found = Get-ChildItem -LiteralPath $foundation -Directory -Filter 'Blender *' -ErrorAction SilentlyContinue |
            Sort-Object -Property Name -Descending |
            ForEach-Object { Join-Path $_.FullName 'blender.exe' } |
            Where-Object { Test-Path -LiteralPath $_ } |
            Select-Object -First 1
        if ($found) {
            return $found
        }
    }
    return $null
}

function Invoke-SmokeTest {
    param(
        [string]$Executable,
        [string]$LogPath,
        [string[]]$Arguments,
        [string]$ExpectedLine,
        [switch]$CheckMaterialFallback
    )
    $allArgs = @($Arguments) + @("-abslog=$LogPath")
    $argLine = Join-WinArgs $allArgs
    $proc = Start-Process -FilePath $Executable -ArgumentList $argLine -NoNewWindow -PassThru
    $null = $proc.Handle
    $proc.WaitForExit()
    if ($proc.ExitCode -ne 0) {
        throw "Smoke test ($ExpectedLine) exited with code $($proc.ExitCode). Log: $LogPath"
    }
    if (-not (Test-Path -LiteralPath $LogPath)) {
        throw "Smoke test ($ExpectedLine) produced no log file at $LogPath."
    }
    if ($CheckMaterialFallback) {
        $fallback = Select-String -LiteralPath $LogPath -Pattern 'Failed to compile Material|Invalid shader map ID'
        if ($null -ne $fallback) {
            throw "Packaged material fell back to a default shader. Log: $LogPath"
        }
    }
    $matched = Select-String -LiteralPath $LogPath -SimpleMatch $ExpectedLine
    if ($null -eq $matched) {
        throw "Expected '$ExpectedLine' in $LogPath."
    }
}

$RepoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path

if (-not $UeRoot) {
    $UeRoot = if ($env:UE_ROOT) { $env:UE_ROOT } else { 'C:\Program Files\Epic Games\UE_5.8' }
}
$Engine = Join-Path $UeRoot 'Engine'
$BuildBat = [System.IO.Path]::Combine($Engine, 'Build', 'BatchFiles', 'Build.bat')
$EditorCmd = [System.IO.Path]::Combine($Engine, 'Binaries', 'Win64', 'UnrealEditor-Cmd.exe')
$RunUat = [System.IO.Path]::Combine($Engine, 'Build', 'BatchFiles', 'RunUAT.bat')
foreach ($required in @($BuildBat, $EditorCmd, $RunUat)) {
    if (-not (Test-Path -LiteralPath $required)) {
        throw "Missing Unreal Engine 5.8 tool: $required (set -UeRoot or `$env:UE_ROOT)."
    }
}

$BlenderExe = Resolve-BlenderPath -ExplicitPath $Blender
if (-not $BlenderExe -or -not (Test-Path -LiteralPath $BlenderExe)) {
    throw "Blender executable not found (install Blender 5.2 LTS or set -Blender / `$env:BLENDER)."
}

if (-not $ScratchRoot) {
    if ($env:DCC_SCRATCH) {
        $ScratchRoot = $env:DCC_SCRATCH
    } elseif ($env:LOCALAPPDATA) {
        $ScratchRoot = Join-Path $env:LOCALAPPDATA 'dcc'
    } else {
        $ScratchRoot = Join-Path ([System.IO.Path]::GetTempPath()) 'dcc'
    }
}
$ScratchRoot = [System.IO.Path]::GetFullPath($ScratchRoot)
if ($ScratchRoot -match '\s') {
    throw "Scratch path '$ScratchRoot' contains whitespace, which breaks RunUAT -AdditionalCookerOptions. Set -ScratchRoot or `$env:DCC_SCRATCH to a path without spaces."
}

New-Item -ItemType Directory -Path $ScratchRoot -Force | Out-Null
$SessionId = [System.Guid]::NewGuid().ToString('N').Substring(0, 8)
$Session = Join-Path $ScratchRoot "win.$SessionId"
$Project = Join-Path $Session 'Undercast'
$CastDir = [System.IO.Path]::Combine($Project, 'Content', 'Cast')
New-Item -ItemType Directory -Path $CastDir -Force | Out-Null

Write-Host "Packaging in $Session"

Copy-Item -LiteralPath (Join-Path $RepoRoot 'Source') -Destination $Project -Recurse
Copy-Item -LiteralPath (Join-Path $RepoRoot 'Config') -Destination $Project -Recurse
Copy-Item -LiteralPath (Join-Path $RepoRoot 'Undercast.uproject') -Destination $Project
Copy-Item -LiteralPath ([System.IO.Path]::Combine($RepoRoot, 'scripts', 'apartment-materials.py')) -Destination $Project
Copy-Item -LiteralPath ([System.IO.Path]::Combine($RepoRoot, 'Art', 'Apartment')) -Destination $Project -Recurse
Copy-Item -LiteralPath ([System.IO.Path]::Combine($RepoRoot, 'Art', 'Rescue')) -Destination $CastDir -Recurse

$ProjectFile = Join-Path $Project 'Undercast.uproject'
$ScriptsDir = Join-Path $RepoRoot 'scripts'
$BakeSpecs = @(
    @{
        Name = 'rescue-poses.py'
        Args = @('-b', '--factory-startup', '--python-exit-code', '1',
                 '-P', (Join-Path $ScriptsDir 'rescue-poses.py'), '--',
                 (Join-Path $CastDir 'Rescue'))
    },
    @{
        Name = 'duchess.py'
        Args = @('-b', '--factory-startup', '--python-exit-code', '1',
                 '-P', (Join-Path $ScriptsDir 'duchess.py'), '--',
                 ([System.IO.Path]::Combine($RepoRoot, 'Art', 'Characters', 'MaineCoon.glb')),
                 $Project)
    },
    @{
        Name = 'jack-fit.py'
        Args = @('-b', '--factory-startup', '--python-exit-code', '1',
                 '-P', (Join-Path $ScriptsDir 'jack-fit.py'), '--',
                 $Project)
    }
)

$BakeJobs = @()
try {
    foreach ($spec in $BakeSpecs) {
        $argLine = Join-WinArgs $spec.Args
        $proc = Start-Process -FilePath $BlenderExe -ArgumentList $argLine -NoNewWindow -PassThru
        $null = $proc.Handle
        $BakeJobs += @{ Name = $spec.Name; Proc = $proc }
    }
    $BakeFailures = @()
    foreach ($job in $BakeJobs) {
        $job.Proc.WaitForExit()
        if ($job.Proc.ExitCode -ne 0) {
            $BakeFailures += "$($job.Name) (exit $($job.Proc.ExitCode))"
        }
    }
    if ($BakeFailures.Count -gt 0) {
        throw "Blender bake failed: $($BakeFailures -join ', ')."
    }
} finally {
    foreach ($job in $BakeJobs) {
        if ($null -ne $job.Proc -and -not $job.Proc.HasExited) {
            try { $job.Proc.Kill() } catch {}
        }
    }
}

foreach ($target in @('UndercastEditor', 'Undercast')) {
    Invoke-Checked -FilePath $BuildBat -StepName "Build $target" -Arguments @(
        $target, 'Win64', 'Development',
        "-Project=$ProjectFile",
        "-UBARootDir=$(Join-Path $Session 'uba')",
        '-UBADisableRemote',
        '-WaitMutex'
    )
}

$ZenPath = Join-Path $Session 'Zen'
$DdcPath = Join-Path $Session 'ddc'

Invoke-Checked -FilePath $EditorCmd -StepName 'apartment-materials.py' -Arguments @(
    $ProjectFile,
    '-run=pythonscript',
    "-script=$(Join-Path $Project 'apartment-materials.py')",
    '-EnablePlugins=PythonScriptPlugin',
    '-unattended', '-NoSound', '-NoSplash', '-nullrhi', '-stdout',
    "-ZenDataPath=$ZenPath"
)

Invoke-Checked -FilePath $RunUat -StepName 'RunUAT BuildCookRun' -Arguments @(
    'BuildCookRun',
    "-project=$ProjectFile",
    '-platform=Win64',
    '-clientconfig=Development',
    '-unattended', '-nop4', '-skipbuildeditor', '-skipbuild',
    '-cook', '-map=/Engine/Maps/Entry', '-stage', '-pak',
    "-AdditionalCookerOptions=-ZenDataPath=$ZenPath -LocalDataCachePath=$DdcPath"
)

$StagedRoot = [System.IO.Path]::Combine($Project, 'Saved', 'StagedBuilds', 'Windows')
$Exe = Join-Path $StagedRoot 'Undercast.exe'
$BinExe = [System.IO.Path]::Combine($StagedRoot, 'Undercast', 'Binaries', 'Win64', 'Undercast.exe')
if (-not (Test-Path -LiteralPath $Exe)) {
    throw "Staged Windows executable not found: $Exe"
}
$TestExe = if (Test-Path -LiteralPath $BinExe) { $BinExe } else { $Exe }
Write-Output $Exe

if ($Test) {
    Invoke-SmokeTest -Executable $TestExe -LogPath (Join-Path $Session 'snow.log') `
        -Arguments @('-SnowTest', '-unattended', '-windowed', '-ResX=1440', '-ResY=900', '-NoSplash', '-NoSound') `
        -ExpectedLine 'Snow test passed'
    Invoke-SmokeTest -Executable $TestExe -LogPath (Join-Path $Session 'test.log') `
        -Arguments @('-RescueTest', '-RenderOffscreen', '-unattended', '-windowed', '-ResX=1440', '-ResY=900', '-NoSplash', '-NoSound') `
        -ExpectedLine 'Rescue test passed'
    Invoke-SmokeTest -Executable $TestExe -LogPath (Join-Path $Session 'apartment.log') `
        -Arguments @('-ApartmentTest', '-unattended', '-windowed', '-ResX=1440', '-ResY=900', '-NoSplash', '-NoSound') `
        -ExpectedLine 'Apartment test passed'
    Invoke-SmokeTest -Executable $TestExe -LogPath (Join-Path $Session 'portrait.log') `
        -Arguments @('-ApartmentTest', '-PortraitTest', '-unattended', '-windowed', '-ResX=1440', '-ResY=900', '-NoSplash', '-NoSound') `
        -ExpectedLine 'Portrait test passed' -CheckMaterialFallback
    Invoke-SmokeTest -Executable $TestExe -LogPath (Join-Path $Session 'night.log') `
        -Arguments @('-NightTest', '-unattended', '-windowed', '-ForceRes', '-ResX=1920', '-ResY=1080', '-NoSplash', '-NoSound') `
        -ExpectedLine 'Night test passed'
    Invoke-SmokeTest -Executable $TestExe -LogPath (Join-Path $Session 'pump.log') `
        -Arguments @('-PumpTest', '-unattended', '-windowed', '-ForceRes', '-ResX=1920', '-ResY=1080', '-NoSplash', '-NoSound') `
        -ExpectedLine 'Pump test passed'
}

if ($Play) {
    $playArgs = @($GameArgs | Where-Object { $null -ne $_ })
    if ($playArgs.Count -gt 0) {
        Start-Process -FilePath $Exe -ArgumentList (Join-WinArgs $playArgs) | Out-Null
    } else {
        Start-Process -FilePath $Exe | Out-Null
    }
}
