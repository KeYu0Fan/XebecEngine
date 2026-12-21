param(
    [string]$Exe = "$PSScriptRoot\struct_bench.exe",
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
        $raw.Add($line)
        if ($line -match '^(.+?)\s+n=(\d+)\s+ns/op=([0-9.]+)') {
            $name = $Matches[1].Trim()
            $val = [double]$Matches[3]
            if (-not $rows.ContainsKey($name)) { $rows[$name] = New-Object System.Collections.Generic.List[double] }
            $rows[$name].Add($val)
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
$result.Add("struct benchmark, median of $Runs runs")
$result.Add("name,median_ns,min_ns,max_ns")
foreach ($name in ($rows.Keys | Sort-Object)) {
    $vals = $rows[$name]
    $med = Get-Median $vals
    $min = ($vals | Measure-Object -Minimum).Minimum
    $max = ($vals | Measure-Object -Maximum).Maximum
    $result.Add(("{0},{1:F2},{2:F2},{3:F2}" -f $name, $med, $min, $max))
}

$rawPath = Join-Path $PSScriptRoot 'runs.txt'
$resultPath = Join-Path $PSScriptRoot 'result.txt'
[IO.File]::WriteAllText($rawPath, (($raw -join "`r`n") + "`r`n"), (New-Object System.Text.UTF8Encoding($false)))
[IO.File]::WriteAllText($resultPath, (($result -join "`r`n") + "`r`n"), (New-Object System.Text.UTF8Encoding($false)))
$result
