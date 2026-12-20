param(
    [string]$Exe = "$PSScriptRoot\realm_bench.exe",
    [int]$Runs = 5
)

$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath $Exe)) {
    throw "benchmark exe not found: $Exe"
}

$rows = @{}
$raw = New-Object System.Collections.Generic.List[string]

for ($r = 1; $r -le $Runs; $r++) {
    $raw.Add("run $r")
    $out = & $Exe 2>&1
    foreach ($line in $out) {
        $raw.Add([string]$line)
        if ($line -match '^([^,]+),threads=(\d+),locked=(\d+),mode=([^,]+),vary=(\d+),total=(\d+),ns_per_pair=([0-9.]+),Mpair_per_sec=([0-9.]+),fail=(\d+),final=(\w+)') {
            $name = $Matches[1]
            $ns = [double]$Matches[7]
            $mp = [double]$Matches[8]
            if (-not $rows.ContainsKey($name)) { $rows[$name] = New-Object System.Collections.Generic.List[double] }
            $rows[$name].Add($ns)
        }
    }
}

function Get-Median($list) {
    $a = @($list | Sort-Object)
    if ($a.Count -eq 0) { return 0 }
    $n = $a.Count
    if ($n % 2 -eq 1) { return $a[($n - 1) / 2] }
    return ($a[$n / 2 - 1] + $a[$n / 2]) / 2.0
}

$result = New-Object System.Collections.Generic.List[string]
$result.Add("realm benchmark, median of $Runs runs")
$result.Add("name,median_ns_per_pair,min_ns_per_pair,max_ns_per_pair,median_Mpair_per_sec")
foreach ($name in ($rows.Keys | Sort-Object)) {
    $vals = $rows[$name]
    $med = Get-Median $vals
    $min = ($vals | Measure-Object -Minimum).Minimum
    $max = ($vals | Measure-Object -Maximum).Maximum
    $mps = if ($med -gt 0) { 1000.0 / $med } else { 0 }
    $result.Add(("{0},{1:F2},{2:F2},{3:F2},{4:F2}" -f $name, $med, $min, $max, $mps))
}

$rawPath = Join-Path $PSScriptRoot 'realm_runs.txt'
$resultPath = Join-Path $PSScriptRoot 'realm_result.txt'
[IO.File]::WriteAllText($rawPath, (($raw -join "`r`n") + "`r`n"), (New-Object System.Text.UTF8Encoding($false)))
[IO.File]::WriteAllText($resultPath, (($result -join "`r`n") + "`r`n"), (New-Object System.Text.UTF8Encoding($false)))
$result
