param(
    [string]$Blender = 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe',
    [switch]$VerifyOnly,
    [switch]$Repeat,
    [switch]$SkipRender
)
$ErrorActionPreference = 'Stop'
if (!(Test-Path -LiteralPath $Blender)) {
    $Blender = (Get-Command blender.exe -ErrorAction Stop).Source
}
function Invoke-SUVBlender([string]$ScriptName, [string[]]$Arguments = @()) {
    $scriptFile = Join-Path $PSScriptRoot $ScriptName
    # Windows PowerShell may represent native stderr warnings as non-terminating errors.
    $ErrorActionPreference = 'Continue'
    $lines = & $Blender -b --factory-startup --python-exit-code 1 --python $scriptFile -- @Arguments 2>&1
    $ErrorActionPreference = 'Stop'
    if ($LASTEXITCODE -ne 0) { $lines | Write-Host; throw "Blender failed in $ScriptName" }
    $lines | Where-Object { $_ -match 'PASS:|PREPARED|FINGERPRINT|SHOT |ERROR' } | Write-Host
    return ($lines | Where-Object { $_ -match '^FINGERPRINT ' })
}
if (!$VerifyOnly) {
    Invoke-SUVBlender 'prepare.py'
    if ($Repeat) {
        $first = Invoke-SUVBlender 'verify.py'
        Invoke-SUVBlender 'prepare.py'
        $second = Invoke-SUVBlender 'verify.py'
        if (!$first -or $first -ne $second) { throw 'Reproduction mismatch' }
        Write-Host 'PASS: independent builds match'
    }
    if (!$SkipRender) { Invoke-SUVBlender 'render.py' }
}
if ($SkipRender) { Invoke-SUVBlender 'verify.py' }
else { Invoke-SUVBlender 'verify.py' @('--renders') }
