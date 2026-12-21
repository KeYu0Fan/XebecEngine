# 压力/并发测试（不放进快速 unit 回归）
# 用法: powershell -NoProfile -ExecutionPolicy Bypass -File doc\test\stress\run.ps1
$ErrorActionPreference = 'Stop'

$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$out = Join-Path $env:TEMP 'xebec_stress_test'
New-Item -ItemType Directory -Force -Path $out | Out-Null

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) { throw 'vswhere.exe not found' }
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'MSVC not found' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path -LiteralPath $vcvars)) { throw "vcvars64.bat not found: $vcvars" }

$commonArgs = @('/nologo', '/W4', '/utf-8', '/std:c11', "/I$root")

$realmArgs = $commonArgs + @(
    '/Fe:realm_stress.exe',
    "$root\doc\test\stress\core\struct\realm_stress.c",
    "$root\core\struct\realm.c"
)

$diagSources = @(
    "$root\doc\test\stress\core\diag\relay_stress.c",
    "$root\core\diag\relay.c",
    "$root\core\mory\mory.c",
    "$root\core\mem.c",
    "$root\core\struct\buffer.c"
)
foreach ($f in Get-ChildItem "$root\core\system" -Filter *.c) { $diagSources += $f.FullName }
$diagArgs = $commonArgs + @('/Fe:relay_stress.exe') + $diagSources + @('/link', 'advapi32.lib', 'user32.lib')

$script:stressFailed = 0
function Build([string]$exe, [string[]]$clArgs) {
    $quoted = ($clArgs | ForEach-Object { '"' + $_ + '"' }) -join ' '
    Push-Location $out
    try {
        cmd /c "call `"$vcvars`" >nul 2>&1 && cl $quoted"
        if ($LASTEXITCODE -ne 0) { Write-Host "$exe build failed"; $script:stressFailed = 1; return }
        cmd /c "`"$out\$exe`""
        if ($LASTEXITCODE -ne 0) { Write-Host "$exe tests failed"; $script:stressFailed = 1 }
    }
    finally { Pop-Location }
}

Build 'realm_stress.exe' $realmArgs
Build 'relay_stress.exe' $diagArgs
if ($script:stressFailed -ne 0) { throw 'some stress tests failed' }
Write-Host 'all stress tests passed'
