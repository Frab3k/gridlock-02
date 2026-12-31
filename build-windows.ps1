param(
    [string]$Bin = "$env:LOCALAPPDATA\GridlockBuild\ucrt64\bin",
    [switch]$PackageOnly
)
$ErrorActionPreference = 'Stop'
$oldPath = $env:PATH
Push-Location $PSScriptRoot
try {
    $env:PATH = "$Bin;$oldPath"
    if (-not (Test-Path "$Bin\g++.exe")) { throw "UCRT64 g++ missing in $Bin" }
    $output = New-Item -ItemType Directory -Force 'build\powisle'
    $exe = Join-Path $output.FullName 'Urban_Explorer.exe'
    if (-not $PackageOnly) {
        & "$Bin\g++.exe" -std=c++17 -O1 '-Wa,-mbig-obj' Urban_Explorer.cpp -o $exe -lSDL3 -lglew32 -lopengl32 -lcairo -lwinhttp '-Wl,--stack,33554432'
        if ($LASTEXITCODE) { throw 'Compilation failed' }
    }
    # Follow the PE import table, copying only the UCRT64 dependencies.
    $seen = @{}
    function Copy-UrbanExplorerDependencies([string]$File) {
        $imports = & "$Bin\objdump.exe" -p $File
        if ($LASTEXITCODE) { throw "Cannot inspect $File" }
        foreach ($line in $imports) {
            if ($line -match 'DLL Name:\s+([^\\/]+\.dll)\s*$') {
                $dll = $Matches[1]
                $source = Join-Path $Bin $dll
                if (!$seen[$dll] -and (Test-Path -LiteralPath $source)) {
                    $seen[$dll] = $true
                    $target = Join-Path $output.FullName $dll
                    if (!(Test-Path -LiteralPath $target) -or
                        (Get-FileHash -LiteralPath $target).Hash -ne (Get-FileHash -LiteralPath $source).Hash) {
                        Copy-Item -LiteralPath $source -Destination $target -Force
                    }
                    Copy-UrbanExplorerDependencies $source
                }
            }
        }
    }
    Copy-UrbanExplorerDependencies $exe
    Copy-Item -LiteralPath MAPA.md -Destination $output.FullName
    if (-not (Test-Path (Join-Path $output.FullName 'rozmowy.txt'))) { Copy-Item -LiteralPath rozmowy.txt -Destination $output.FullName }
    Copy-Item -LiteralPath vendor/picojson.h -Destination (Join-Path $output.FullName "picojson-notice.txt")
    foreach ($city in 'powisle-osm') {
        $dest = New-Item -ItemType Directory -Force (Join-Path $output.FullName "worlds\$city")
        foreach ($json in Get-ChildItem "worlds\$city\*.json") {
            $to = Join-Path $dest.FullName $json.Name
            if (!(Test-Path -LiteralPath $to) -or $json.Name -in 'geo.json','looks.json','people.json') { Copy-Item -LiteralPath $json.FullName -Destination $to }
        }
    }
    Write-Output "Ready: $exe ($($seen.Count) DLLs)"
} finally {
    $env:PATH = $oldPath
    Pop-Location
}
