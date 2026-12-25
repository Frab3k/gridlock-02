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
    $output = New-Item -ItemType Directory -Force build
    $exe = Join-Path $output.FullName 'gridlock.exe'
    if (-not $PackageOnly) {
        & "$Bin\g++.exe" -std=c++17 -O1 '-Wa,-mbig-obj' gridlock.cpp -o $exe -lSDL3 -lglew32 -lopengl32 -lcairo '-Wl,--stack,33554432'
        if ($LASTEXITCODE) { throw 'Compilation failed' }
    }
    # Follow the PE import table, copying only the UCRT64 dependencies.
    $seen = @{}
    function Copy-GridlockDependencies([string]$File) {
        $imports = & "$Bin\objdump.exe" -p $File
        if ($LASTEXITCODE) { throw "Cannot inspect $File" }
        foreach ($line in $imports) {
            if ($line -match 'DLL Name:\s+([^\\/]+\.dll)\s*$') {
                $dll = $Matches[1]
                $source = Join-Path $Bin $dll
                if (!$seen[$dll] -and (Test-Path -LiteralPath $source)) {
                    $seen[$dll] = $true
                    Copy-Item -LiteralPath $source -Destination $output.FullName -Force
                    Copy-GridlockDependencies $source
                }
            }
        }
    }
    Copy-GridlockDependencies $exe
    Write-Output "Ready: $exe ($($seen.Count) DLLs)"
} finally {
    $env:PATH = $oldPath
    Pop-Location
}
