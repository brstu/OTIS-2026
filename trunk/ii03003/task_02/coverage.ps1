$ErrorActionPreference = 'Stop'
$build = Join-Path $PSScriptRoot 'build-tests'
$objects = 'src/CMakeFiles/otis_ii03003_task02_models.dir'
$gcov = (Get-Command gcov.exe -ErrorAction Stop).Source
$report = @('Module | Covered lines / total | Line coverage')
$allLines = 0
$allCovered = 0

foreach ($module in @('models.cpp', 'simulation.cpp', 'stability.cpp')) {
    $notes = Join-Path $objects "$module.gcno"
    if (-not (Test-Path -LiteralPath (Join-Path $build $notes))) {
        $notes = Join-Path $objects "$module.o.gcno"
    }

    $data = [IO.Path]::ChangeExtension($notes, '.gcda')
    if (-not (Test-Path -LiteralPath (Join-Path $build $data))) {
        throw "Missing coverage data for $module"
    }

    Push-Location -LiteralPath $build
    try {
        $summary = & $gcov -n $notes
    } finally {
        Pop-Location
    }
    if ($LASTEXITCODE -ne 0) { throw "gcov failed for $module" }

    $sourceFound = $false
    $lines = 0
    foreach ($line in $summary) {
        if ($line -match "^File '(.+)'$") {
            $sourceFound = [IO.Path]::GetFileName($Matches[1]) -eq $module
        } elseif ($sourceFound -and $line -match '^Lines executed:([0-9.]+)% of ([0-9]+)') {
            $fraction = [double]::Parse($Matches[1], [Globalization.CultureInfo]::InvariantCulture)
            $lines = [int]$Matches[2]
            $covered = [int][Math]::Round($fraction * $lines / 100)
            break
        }
    }
    if ($lines -eq 0) { throw "gcov did not report executable lines for $module" }

    $report += '{0} | {1}/{2} | {3:F2}%' -f $module, $covered, $lines, (100.0 * $covered / $lines)
    $allCovered += $covered
    $allLines += $lines
}

$report += 'Total | {0}/{1} | {2:F2}%' -f $allCovered, $allLines, (100.0 * $allCovered / $allLines)
$report | Set-Content -LiteralPath (Join-Path $build 'coverage.txt') -Encoding Ascii
$report



$rows = foreach ($line in $report | Select-Object -Skip 1) {
    $cells = foreach ($value in $line -split ' \| ') {
        '<td>' + [Net.WebUtility]::HtmlEncode($value) + '</td>'
    }
    '<tr>' + ($cells -join '') + '</tr>'
}
$rows = $rows -join [Environment]::NewLine
@"
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Lab 2 - Variant 12 - Coverage</title>
<style>
body { font: 16px system-ui, sans-serif; max-width: 48rem; margin: 3rem auto; padding: 0 1rem; color: #17233a; }
table { border-collapse: collapse; width: 100%; }
th, td { padding: .8rem; border-bottom: 1px solid #d6deeb; text-align: left; }
th, tbody tr:last-child { background: #eaf0f8; font-weight: bold; }
</style>
</head>
<body>
<h1>Lab 2 / Variant 12</h1>
<p>Model library line coverage. Required minimum: 75%.</p>
<table>
<thead><tr><th scope="col">Module</th><th scope="col">Covered lines / total</th><th scope="col">Coverage</th></tr></thead>
<tbody>
$rows
</tbody>
</table>
</body>
</html>
"@ | Set-Content -LiteralPath (Join-Path $build 'coverage.html') -Encoding UTF8

if ($allCovered * 100 -lt $allLines * 75) {
    throw 'Line coverage is below the required 75%.'
}