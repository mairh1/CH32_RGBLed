param(
    [Parameter(Mandatory = $false)]
    [string]$ProjectRoot = "",

    [Parameter(Mandatory = $false)]
    [string]$Compiler = "E:\MounRiver\MounRiver_Studio2\resources\app\resources\win32\components\WCH\Toolchain\RISC-V Embedded GCC\bin\riscv-none-embed-gcc.exe",

    [Parameter(Mandatory = $false)]
    [string]$OutputPath = ""
)

$ErrorActionPreference = "Stop"

if ([string]::IsNullOrWhiteSpace($ProjectRoot)) {
    $ProjectRoot = Split-Path -Parent $PSScriptRoot
}

$projectPath = (Resolve-Path -LiteralPath $ProjectRoot).Path
$compilerPath = (Resolve-Path -LiteralPath $Compiler).Path
$headerRoots = @("User", "app", "bsp", "config", "driver", "middleware")
$excludedHeaders = @("system_ch32l103.h", "ch32l103_it.h")

$headers = @(
    foreach ($root in $headerRoots) {
        Get-ChildItem -LiteralPath (Join-Path $projectPath $root) -Recurse -File -Filter "*.h"
    }
) | Where-Object {
    ($_.Name -notlike "_*") -and ($excludedHeaders -notcontains $_.Name)
} | Sort-Object FullName

$includeDirectories = @($projectPath)
$includeDirectories += @($headers | ForEach-Object { $_.DirectoryName })
$includeDirectories += @(
    (Join-Path $projectPath "Core"),
    (Join-Path $projectPath "Debug"),
    (Join-Path $projectPath "Peripheral\inc")
)
$includeDirectories = @($includeDirectories | Sort-Object -Unique)

$commonArguments = @(
    "-march=rv32imacxw",
    "-mabi=ilp32",
    "-std=gnu11",
    "-fsyntax-only",
    "-Wall",
    "-Wextra",
    "-Werror"
)
foreach ($directory in $includeDirectories) {
    $commonArguments += "-I$directory"
}

$temporaryFile = Join-Path ([System.IO.Path]::GetTempPath()) ("ch32-header-probe-" + [guid]::NewGuid().ToString("N") + ".c")
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$failures = @()
$checked = @()

try {
    foreach ($header in $headers) {
        $relative = $header.FullName.Substring($projectPath.Length + 1).Replace("\", "/")
        $source = "#include `"$relative`"`nint ch32_header_probe(void) { return 0; }`n"
        [System.IO.File]::WriteAllText($temporaryFile, $source, $utf8NoBom)

        $diagnostics = @(& $compilerPath @commonArguments $temporaryFile 2>&1)
        $exitCode = $LASTEXITCODE
        $checked += $relative

        if ($exitCode -ne 0) {
            $failures += [PSCustomObject]@{
                header = $relative
                exit_code = $exitCode
                diagnostics = ($diagnostics -join "`n")
            }
        }
    }
}
finally {
    if (Test-Path -LiteralPath $temporaryFile) {
        Remove-Item -LiteralPath $temporaryFile -Force
    }
}

$result = [PSCustomObject]@{
    status = $(if ($failures.Count -eq 0) { "PASS" } else { "FAIL" })
    compiler = $compilerPath
    compiler_sha256 = (Get-FileHash -LiteralPath $compilerPath -Algorithm SHA256).Hash
    checked_count = $checked.Count
    checked = $checked
    failures = $failures
}

$resultJson = $result | ConvertTo-Json -Depth 5
if (-not [string]::IsNullOrWhiteSpace($OutputPath)) {
    $resolvedOutput = if ([System.IO.Path]::IsPathRooted($OutputPath)) {
        $OutputPath
    }
    else {
        Join-Path $projectPath $OutputPath
    }
    $outputDirectory = Split-Path -Parent $resolvedOutput
    if (-not (Test-Path -LiteralPath $outputDirectory)) {
        New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
    }
    [System.IO.File]::WriteAllText($resolvedOutput, $resultJson + "`n", $utf8NoBom)
}
$resultJson
if ($failures.Count -ne 0) {
    exit 1
}
