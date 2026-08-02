param(
    [Parameter(Mandatory = $false)]
    [string]$ProjectRoot = "",

    [Parameter(Mandatory = $false)]
    [string]$EvidenceDirectory = "release\V2.1.0\evidence"
)

$ErrorActionPreference = "Stop"

if ([string]::IsNullOrWhiteSpace($ProjectRoot)) {
    $ProjectRoot = Split-Path -Parent $PSScriptRoot
}

$projectPath = (Resolve-Path -LiteralPath $ProjectRoot).Path
$buildPath = Join-Path $projectPath "obj"
$evidencePath = Join-Path $projectPath $EvidenceDirectory
$toolBin = "E:\MounRiver\MounRiver_Studio2\resources\app\resources\win32\components\WCH\Toolchain\RISC-V Embedded GCC\bin"
$makePath = "E:\MounRiver\MounRiver_Studio2\resources\app\resources\win32\others\Build_Tools\Make\bin\make.exe"
$compilerPath = Join-Path $toolBin "riscv-none-embed-gcc.exe"
$nmPath = Join-Path $toolBin "riscv-none-embed-nm.exe"
$readelfPath = Join-Path $toolBin "riscv-none-embed-readelf.exe"
$sizePath = Join-Path $toolBin "riscv-none-embed-size.exe"
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)

$expectedCompilerHash = "154EFFF763D9480D3FDC946ED1423928C43C478498A48D95A534EE88F4BBD5EA"
$expectedMakeHash = "4B2EB22350228480D88ADC924D1C94B73E39EFAE365D78C8B8C45374AFD017F6"

function Write-Utf8Text([string]$Path, [string[]]$Lines) {
    [System.IO.File]::WriteAllLines($Path, $Lines, $utf8NoBom)
}

function Write-Json([string]$Path, $Value) {
    $json = $Value | ConvertTo-Json -Depth 10
    [System.IO.File]::WriteAllText($Path, $json + "`n", $utf8NoBom)
}

function Invoke-Captured([string]$FilePath, [string[]]$Arguments) {
    $output = @(& $FilePath @Arguments 2>&1 | ForEach-Object { $_.ToString() })
    [PSCustomObject]@{
        exit_code = $LASTEXITCODE
        output = $output
    }
}

foreach ($requiredPath in @($buildPath, $compilerPath, $makePath, $nmPath, $readelfPath, $sizePath)) {
    if (-not (Test-Path -LiteralPath $requiredPath)) {
        throw "Required release input not found: $requiredPath"
    }
}

New-Item -ItemType Directory -Path $evidencePath -Force | Out-Null

$compilerHash = (Get-FileHash -LiteralPath $compilerPath -Algorithm SHA256).Hash
$makeHash = (Get-FileHash -LiteralPath $makePath -Algorithm SHA256).Hash
if ($compilerHash -ne $expectedCompilerHash) {
    throw "Compiler hash mismatch: $compilerHash"
}
if ($makeHash -ne $expectedMakeHash) {
    throw "GNU Make hash mismatch: $makeHash"
}

$globalConfig = Get-Content -LiteralPath (Join-Path $projectPath "config\config_global.h") -Raw -Encoding UTF8
if ($globalConfig -notmatch '(?m)^#define\s+APP_DEBUG\s+0\b') {
    throw "Production build requires APP_DEBUG=0"
}
if (($globalConfig -notmatch '(?m)^#define\s+FW_VERSION_MAJOR\s+2\b') -or
    ($globalConfig -notmatch '(?m)^#define\s+FW_VERSION_MINOR\s+1\b') -or
    ($globalConfig -notmatch '(?m)^#define\s+FW_VERSION_PATCH\s+0\b')) {
    throw "Firmware version macros do not equal 2.1.0"
}

$activeMakefiles = @()
foreach ($line in (Get-Content -LiteralPath (Join-Path $buildPath "makefile") -Encoding Default)) {
    if ($line -match '^-include\s+(.+subdir\.mk)\s*$') {
        $activeMakefile = Join-Path $buildPath $Matches[1]
        if (-not (Test-Path -LiteralPath $activeMakefile -PathType Leaf)) {
            throw "Active MRS make fragment is missing: $activeMakefile"
        }
        $activeMakefiles += $activeMakefile
    }
}
if ($activeMakefiles.Count -eq 0) {
    throw "No active MRS subdir.mk files were declared by obj/makefile"
}

$compilerRecipes = @(
    foreach ($activeMakefile in $activeMakefiles) {
        Select-String -LiteralPath $activeMakefile -Pattern 'riscv-none-embed-gcc .* -c -o '
    }
)
if ($compilerRecipes.Count -eq 0) {
    throw "No generated MRS C compiler recipes were found"
}
foreach ($recipe in $compilerRecipes) {
    if (($recipe.Line -notmatch ' -O0 ') -or ($recipe.Line -notmatch ' -g ')) {
        throw "Generated MRS recipe does not preserve -O0 -g: $($recipe.Path):$($recipe.LineNumber)"
    }
    if ($recipe.Line -match ' -DDEBUG(?:=|\s)') {
        throw "WCH DEBUG selector must retain the vendor default: $($recipe.Path):$($recipe.LineNumber)"
    }
}

$compilerVersion = Invoke-Captured $compilerPath @("--version")
$makeVersion = Invoke-Captured $makePath @("--version")
if (($compilerVersion.exit_code -ne 0) -or ($makeVersion.exit_code -ne 0)) {
    throw "Unable to query controlled tool versions"
}

$toolchainLock = [ordered]@{
    schema_version = "1.0"
    release = "CH32_RGBled V2.1.0"
    release_date = "2026-08-01"
    compiler = [ordered]@{
        path = $compilerPath
        version = $compilerVersion.output[0]
        sha256 = $compilerHash
    }
    make = [ordered]@{
        path = $makePath
        version = $makeVersion.output[0]
        sha256 = $makeHash
    }
    auxiliary_tools = @(
        [ordered]@{ name = "riscv-none-embed-nm"; path = $nmPath; sha256 = (Get-FileHash -LiteralPath $nmPath -Algorithm SHA256).Hash },
        [ordered]@{ name = "riscv-none-embed-readelf"; path = $readelfPath; sha256 = (Get-FileHash -LiteralPath $readelfPath -Algorithm SHA256).Hash },
        [ordered]@{ name = "riscv-none-embed-size"; path = $sizePath; sha256 = (Get-FileHash -LiteralPath $sizePath -Algorithm SHA256).Hash }
    )
    target_flags = @("-march=rv32imacxw", "-mabi=ilp32")
    language_standard = "gnu11"
    application_debug_macro = 0
    wch_debug_selector = "vendor-default"
    optimization = "-O0"
    debug_information = "-g"
    active_makefile_count = $activeMakefiles.Count
    compiler_recipe_count = $compilerRecipes.Count
}
Write-Json (Join-Path $evidencePath "toolchain-lock.json") $toolchainLock

$artifactFiles = [ordered]@{
    elf = "CH32L103F8U.elf"
    hex = "CH32L103F8U.hex"
    map = "CH32L103F8U.map"
    lst = "CH32L103F8U.lst"
}
$buildResults = @()
$originalPath = $env:Path

try {
    $env:Path = $toolBin + ";" + $env:Path
    Push-Location $buildPath
    try {
        foreach ($index in 1..2) {
            $build = Invoke-Captured $makePath @("-B", "all")
            Write-Utf8Text (Join-Path $evidencePath ("build-{0}.txt" -f $index)) $build.output

            if ($build.exit_code -ne 0) {
                throw "Release build $index failed with exit code $($build.exit_code)"
            }
            if (($build.output -join "`n") -match '(?im)\bwarning:') {
                throw "Release build $index emitted at least one warning"
            }

            $hashes = [ordered]@{}
            foreach ($artifactName in $artifactFiles.Keys) {
                $artifactPath = Join-Path $buildPath $artifactFiles[$artifactName]
                if (-not (Test-Path -LiteralPath $artifactPath -PathType Leaf)) {
                    throw "Release build $index did not produce $artifactPath"
                }
                $hashes[$artifactName] = (Get-FileHash -LiteralPath $artifactPath -Algorithm SHA256).Hash
            }

            $buildResults += [PSCustomObject][ordered]@{
                index = $index
                command = "make.exe -B all"
                exit_code = $build.exit_code
                warning_count = 0
                artifacts = $hashes
            }
        }
    }
    finally {
        Pop-Location
    }
}
finally {
    $env:Path = $originalPath
}

$firstHashes = $buildResults[0].artifacts | ConvertTo-Json -Compress
$secondHashes = $buildResults[1].artifacts | ConvertTo-Json -Compress
if ($firstHashes -ne $secondHashes) {
    throw "Two forced release builds produced different artifact hashes"
}

$elfPath = Join-Path $buildPath $artifactFiles.elf
Push-Location $buildPath
try {
    $readelf = Invoke-Captured $readelfPath @("-h", $artifactFiles.elf)
    $symbols = Invoke-Captured $nmPath @("--defined-only", $artifactFiles.elf)
    $size = Invoke-Captured $sizePath @("--format=berkeley", $artifactFiles.elf)
}
finally {
    Pop-Location
}
if (($readelf.exit_code -ne 0) -or ($symbols.exit_code -ne 0) -or ($size.exit_code -ne 0)) {
    throw "ELF inspection tool failed"
}
Write-Utf8Text (Join-Path $evidencePath "elf-header.txt") $readelf.output
Write-Utf8Text (Join-Path $evidencePath "elf-symbols.txt") $symbols.output
Write-Utf8Text (Join-Path $evidencePath "size.txt") $size.output

$symbolNames = @(
    foreach ($line in $symbols.output) {
        if ($line -match '^\s*[0-9A-Fa-f]+\s+\S\s+(\S+)\s*$') {
            $Matches[1]
        }
    }
)
$forbiddenSymbols = @("printf", "_write", "USART_Printf_Init")
$requiredSymbols = @(
    "main",
    "TIM2_IRQHandler",
    "DMA1_Channel1_IRQHandler",
    "DMA1_Channel5_IRQHandler",
    "EXTI0_IRQHandler",
    "EXTI9_5_IRQHandler"
)
$presentForbidden = @($forbiddenSymbols | Where-Object { $symbolNames -contains $_ })
$missingRequired = @($requiredSymbols | Where-Object { $symbolNames -notcontains $_ })
$mapCheck = [ordered]@{
    status = $(if (($presentForbidden.Count -eq 0) -and ($missingRequired.Count -eq 0)) { "PASS" } else { "FAIL" })
    forbidden_symbols = $forbiddenSymbols
    present_forbidden_symbols = $presentForbidden
    required_symbols = $requiredSymbols
    missing_required_symbols = $missingRequired
    note = "Discarded input sections are not treated as linked symbols; the final ELF symbol table is authoritative."
}
Write-Json (Join-Path $evidencePath "map-check.json") $mapCheck
if ($mapCheck.status -ne "PASS") {
    throw "Final ELF symbol policy failed"
}

$buildRecord = [ordered]@{
    schema_version = "1.0"
    release = "CH32_RGBled V2.1.0"
    configuration = "MRS 2.5.0; GNU11; rv32imacxw/ilp32; APP_DEBUG=0; WCH DEBUG vendor-default; -O0 -g"
    command = "make.exe -B all (executed twice)"
    working_directory = "obj"
    exit_code = 0
    deterministic = $true
    builds = $buildResults
    final_elf_checks = [ordered]@{
        header_exit_code = $readelf.exit_code
        symbols_exit_code = $symbols.exit_code
        size_exit_code = $size.exit_code
        symbol_policy = "PASS"
    }
    evidence_files = @(
        "release/V2.1.0/evidence/toolchain-lock.json",
        "release/V2.1.0/evidence/build-1.txt",
        "release/V2.1.0/evidence/build-2.txt",
        "release/V2.1.0/evidence/elf-header.txt",
        "release/V2.1.0/evidence/elf-symbols.txt",
        "release/V2.1.0/evidence/size.txt",
        "release/V2.1.0/evidence/map-check.json"
    )
}
Write-Json (Join-Path $evidencePath "build-record.json") $buildRecord

$buildRecord | ConvertTo-Json -Depth 10
