# Build and run unit tests (math / format / as / struct / system / diag)
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File doc\test\run.ps1
$ErrorActionPreference = 'Stop'

$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$out = Join-Path $env:TEMP 'xebec_unit_test'
New-Item -ItemType Directory -Force -Path $out | Out-Null

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) { throw 'vswhere.exe not found' }
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'MSVC not found' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path -LiteralPath $vcvars)) { throw "vcvars64.bat not found: $vcvars" }

# math: self-contained runner
$mathRunner = Join-Path $PSScriptRoot 'unit\core\math\run.ps1'
& powershell -NoProfile -ExecutionPolicy Bypass -File $mathRunner -RepoRoot $root
if ($LASTEXITCODE -ne 0) { throw 'math tests failed' }

$commonArgs = @('/nologo', '/W4', '/utf-8', '/std:c11', "/I$root")

# format
$formatSources = @("$root\doc\test\unit\core\format\test_format.c", "$root\core\format.c", "$root\core\mem.c")
$formatArgs = $commonArgs + @('/Fe:test_format.exe') + $formatSources + @('/link', 'advapi32.lib', 'user32.lib')

# as/ini
$asSources = @(
    "$root\doc\test\unit\core\as\test.c",
    "$root\core\as\ini.c",
    "$root\core\error.c",
    "$root\core\struct\arena.c",
    "$root\core\struct\string.c",
    "$root\core\mem.c"
)
$asArgs = $commonArgs + @('/Fe:test_as.exe') + $asSources + @('/link', 'advapi32.lib', 'user32.lib')

# struct: exclude realm.c
$structSources = @("$root\doc\test\unit\core\struct\test_struct.c")
foreach ($f in Get-ChildItem "$root\core\struct" -Filter *.c) {
    if ($f.Name -ne 'realm.c') { $structSources += $f.FullName }
}
$structSources += "$root\core\mem.c"
$structSources += "$root\core\algo\sort.c"
$structArgs = $commonArgs + @('/Fe:test_struct.exe') + $structSources + @('/link', 'advapi32.lib', 'user32.lib')

# realm
$realmSources = @("$root\doc\test\unit\core\struct\test_realm.c", "$root\core\struct\realm.c")
$realmArgs = $commonArgs + @('/Fe:test_realm.exe') + $realmSources + @('/link', 'advapi32.lib', 'user32.lib')

# system: all sources
$sysSources = @("$root\doc\test\unit\core\system\test_system.c")
foreach ($f in Get-ChildItem "$root\core\system" -Filter *.c) { $sysSources += $f.FullName }
$sysArgs = $commonArgs + @('/Fe:test_system.exe') + $sysSources + @('/link', 'advapi32.lib', 'user32.lib')

# diag/relay: needs system + mory + mem
$diagSources = @(
    "$root\doc\test\unit\core\diag\test_relay.c",
    "$root\core\diag\relay.c",
    "$root\core\mory\mory.c",
    "$root\core\mem.c",
    "$root\core\struct\buffer.c"
)
foreach ($f in Get-ChildItem "$root\core\system" -Filter *.c) { $diagSources += $f.FullName }
$diagArgs = $commonArgs + @('/Fe:test_relay.exe') + $diagSources + @('/link', 'advapi32.lib', 'user32.lib')

# diag/log/debug: relay + format + string + mory
$logDebugSources = @(
    "$root\doc\test\unit\core\diag\test_log_debug.c",
    "$root\core\diag\relay.c",
    "$root\core\diag\log.c",
    "$root\core\diag\debug.c",
    "$root\core\format.c",
    "$root\core\struct\string.c",
    "$root\core\struct\buffer.c",
    "$root\core\mory\mory.c",
    "$root\core\mem.c"
)
foreach ($f in Get-ChildItem "$root\core\system" -Filter *.c) { $logDebugSources += $f.FullName }
$logDebugArgs = $commonArgs + @('/Fe:test_log_debug.exe') + $logDebugSources + @('/link', 'advapi32.lib', 'user32.lib')

function Build([string]$exe, [string[]]$clArgs) {
    $quoted = ($clArgs | ForEach-Object { '"' + $_ + '"' }) -join ' '
    Push-Location $out
    try {
        cmd /c "call `"$vcvars`" >nul 2>&1 && cl $quoted"
        if ($LASTEXITCODE -ne 0) { throw "$exe build failed" }
        cmd /c "`"$out\$exe`""
        if ($LASTEXITCODE -ne 0) { throw "$exe tests failed" }
    }
    finally { Pop-Location }
}

Build 'test_format.exe' $formatArgs
Build 'test_as.exe' $asArgs
Build 'test_struct.exe' $structArgs
Build 'test_realm.exe' $realmArgs
Build 'test_system.exe' $sysArgs
Build 'test_relay.exe' $diagArgs
Build 'test_log_debug.exe' $logDebugArgs
Write-Host 'all unit tests passed'
