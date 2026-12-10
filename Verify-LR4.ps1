param([ValidateSet('Release','Debug')][string]$Configuration = 'Release')
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$exe = Join-Path $root "x64\$Configuration\DepthMapConverter.exe"
if (-not (Test-Path -LiteralPath $exe)) { throw "Build $Configuration x64 in Visual Studio first: $exe" }
$cases = @(
    @{ Config = 'Configs/lambert.json'; Model = 'lambert'; Format = 'vrml'; File = 'Output/variant7.vrml'; Vertices = 138338; Triangles = 268483 },
    @{ Config = 'Configs/phong.json'; Model = 'phong'; Format = 'obj'; File = 'Output/variant7.obj'; Vertices = 138338; Triangles = 268483 },
    @{ Config = 'Configs/oren_nayar.json'; Model = 'oren_nayar'; Format = 'ply'; File = 'Output/variant7.ply'; Vertices = 138338; Triangles = 268483 },
    @{ Config = 'Configs/test.json'; Model = 'lambert'; Format = 'vrml'; File = 'Output/test.vrml'; Vertices = 80492; Triangles = 159874 }
)
Push-Location (Join-Path $root 'DepthMapConverter')
try {
    $hashes = @()
    $rows = foreach ($case in $cases) {
        $result = & $exe --config $case.Config --check 2>&1
        $exit = $LASTEXITCODE
        $text = $result -join "`n"
        if ($exit -ne 0) { throw "Failed: $($case.Config)`n$text" }
        if ($text -notmatch "(?m)^Vertices: $($case.Vertices)\s*$" -or $text -notmatch "(?m)^Triangles: $($case.Triangles)\s*$") { throw "Wrong mesh counts: $($case.Config)" }
        if ($text -notmatch "(?m)^Reflection: $($case.Model)\s*$" -or $text -notmatch "(?m)^Export format: $($case.Format)\s*$") { throw "Wrong model or format: $($case.Config)" }
        if ($text -notmatch '(?m)^Visible pixels: ([1-9][0-9]*)\s*$') { throw "Empty image: $($case.Config)" }
        $pixels = $Matches[1]
        if ($text -notmatch '(?m)^Image checksum: ([0-9]+)\s*$') { throw "Missing image checksum" }
        $hash = $Matches[1]
        $hashes += $hash
        if (-not (Test-Path -LiteralPath $case.File) -or (Get-Item -LiteralPath $case.File).Length -le 0) { throw "Missing output: $($case.File)" }
        [pscustomobject]@{ Input = if ($case.Config -eq 'Configs/test.json') {'Test'} else {'Variant7'}; Reflection = $case.Model; Format = $case.Format; Vertices = $case.Vertices; Triangles = $case.Triangles; Pixels = $pixels; Status = 'PASS' }
    }
    if (($hashes[0..2] | Sort-Object -Unique).Count -ne 3) { throw 'Reflection images must be different' }
    Copy-Item -LiteralPath 'Output/variant7.vrml' -Destination 'Output/variant7.wrl' -Force
    $rows | Format-Table -AutoSize
    Write-Host 'PASS: all configs, mesh counts, three exports and distinct reflection images.' -ForegroundColor Green
    Write-Host 'Files: DepthMapConverter/Output/'
} finally { Pop-Location }
