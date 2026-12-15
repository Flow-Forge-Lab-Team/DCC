# Run main, a PR or a branch locally on Windows, with no production access. Owner-run.
# usage: .\scripts\try.ps1 <main|PR number|branch> [-Test] [<game args...>]
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$Ref,
    [switch]$Test,
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$GameArgs
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Invoke-GitQuiet {
    param([string[]]$Arguments)
    $prev = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        $output = & git @Arguments 2>$null
        $code = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $prev
    }
    return @{ Code = $code; Output = $output }
}

if ($null -eq (Get-Command git -ErrorAction SilentlyContinue)) {
    throw "git is required on PATH."
}

$rootResult = Invoke-GitQuiet @('-C', $PSScriptRoot, 'rev-parse', '--show-toplevel')
if ($rootResult.Code -ne 0) {
    throw "scripts/try.ps1: failed to resolve git repository root."
}
$Root = (($rootResult.Output | Out-String).Trim())

$Rev = 'FETCH_HEAD'
if ($Ref -eq 'main') {
    & git -C $Root fetch -q origin main
    if ($LASTEXITCODE -ne 0) {
        throw "scripts/try.ps1: failed to fetch origin/main."
    }
} elseif ($Ref -match '^\d+$') {
    & git -C $Root fetch -q origin "pull/$Ref/head"
    if ($LASTEXITCODE -ne 0) {
        throw "scripts/try.ps1: failed to fetch PR #$Ref from origin."
    }
} else {
    # A branch on origin wins; one that exists only here is tried from here.
    $fetched = Invoke-GitQuiet @('-C', $Root, 'fetch', '-q', 'origin', $Ref)
    if ($fetched.Code -ne 0) {
        $local = Invoke-GitQuiet @('-C', $Root, 'rev-parse', '-q', '--verify', "refs/heads/$Ref^{commit}")
        if ($local.Code -ne 0) {
            throw "scripts/try.ps1: no branch $Ref on origin or here."
        }
        $Rev = (($local.Output | Out-String).Trim())
    }
}

$shaResult = Invoke-GitQuiet @('-C', $Root, 'rev-parse', '--verify', "$Rev^{commit}")
if ($shaResult.Code -ne 0) {
    throw "scripts/try.ps1: could not resolve commit for $Ref."
}
$Sha = (($shaResult.Output | Out-String).Trim())
$ShortSha = $Sha.Substring(0, 7)

$RepoName = Split-Path -Path $Root -Leaf
$TryDir = if ($env:TRY_DIR) {
    $env:TRY_DIR
} else {
    Join-Path ([System.IO.Path]::GetTempPath()) "try-$RepoName"
}

# Never force: a try folder with changes in it is left alone.
if (-not (Test-Path -LiteralPath $TryDir)) {
    $null = Invoke-GitQuiet @('-C', $Root, 'worktree', 'prune')
    $null = Invoke-GitQuiet @('-C', $Root, 'worktree', 'remove', $TryDir)
} else {
    $removed = Invoke-GitQuiet @('-C', $Root, 'worktree', 'remove', $TryDir)
    if ($removed.Code -ne 0) {
        throw "scripts/try.ps1: $TryDir has changes or isn't a try checkout; save or move them, then run it again."
    }
}

& git -C $Root worktree add -q --detach $TryDir $Sha
if ($LASTEXITCODE -ne 0) {
    throw "scripts/try.ps1: failed to create detached worktree at $TryDir."
}

Write-Host "try: $Ref at $ShortSha in $TryDir"

$WinScript = [System.IO.Path]::Combine($TryDir, 'scripts', 'win.ps1')
if (-not (Test-Path -LiteralPath $WinScript)) {
    throw "scripts/try.ps1: revision $ShortSha does not include scripts/win.ps1."
}

$winParams = @{}
if ($Test) {
    $winParams['Test'] = $true
} else {
    $winParams['Play'] = $true
}
$extraArgs = @($GameArgs | Where-Object { $null -ne $_ })
if ($extraArgs.Count -gt 0) {
    $winParams['GameArgs'] = $extraArgs
}
& $WinScript @winParams
