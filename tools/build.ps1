<#
.SYNOPSIS
  Runs the whole decomp pipeline: baserom check -> RTTI -> headers -> Ghidra (import/analyse once, then apply
  names + types and decompile) -> src/ -> docs/progress.md.

.EXAMPLE
  pwsh tools/build.ps1
  pwsh tools/build.ps1 -Reanalyze            # throw away build/ghidra and import the baserom again
  pwsh tools/build.ps1 -SeedProject D:\x\RedAlert.gpr   # start from an already analysed Ghidra project copy
  pwsh tools/build.ps1 -LowPriority          # keep the PC responsive (below-normal priority)
#>
param(
    [string]$Ghidra = $(if ($env:GHIDRA_INSTALL_DIR) { $env:GHIDRA_INSTALL_DIR } elseif (Test-Path "$PSScriptRoot\..\..\ghidra_app\support\analyzeHeadless.bat") { (Resolve-Path "$PSScriptRoot\..\..\ghidra_app").Path } else { "C:\ghidra" }),
    [string]$Python = $(if ($env:RA_PYTHON) { $env:RA_PYTHON } else { (Get-Command python -ErrorAction SilentlyContinue).Source }),
    [string]$SeedProject = "",
    [switch]$Reanalyze,
    [int]$Timeout = 60,
    [int]$Workers = 4,   # decompiler processes running at once
    [switch]$NoExport,
    [switch]$LowPriority
)
$ErrorActionPreference = "Stop"
# -LowPriority: run everything (and every child: java, python) below normal priority
if ($LowPriority) { try { (Get-Process -Id $PID).PriorityClass = "BelowNormal" } catch {} }

$Repo = Split-Path -Parent $PSScriptRoot
$Rom = Join-Path $Repo "baserom\RA_ipad_1.8.20"
$Build = Join-Path $Repo "build"
$Proj = Join-Path $Build "ghidra"
$Headless = Join-Path $Ghidra "support\analyzeHeadless.bat"
$ExpectedSha1 = "1cfff70df841d78427f04b5d45e1a49b07a3b9c0"

function Step($msg) { Write-Host "== $msg" -ForegroundColor Cyan }
function Py { & $Python @args; if ($LASTEXITCODE -ne 0) { throw "python $($args[0]) failed ($LASTEXITCODE)" } }
function Headless([string[]]$a, [string]$log) {
    $env:JAVA_TOOL_OPTIONS = "-Dapplication.settingsdir=$Build\ghidra_settings"
    & $Headless @a *> $log
    $code = $LASTEXITCODE
    Select-String -Path $log -Pattern "ImportOptions:|RetryConventions:|ApplyTypes:|ApplySymbols:|ExportLayout:|ExportC: .*written|ERROR|Exception" |
        Select-Object -First 20 | ForEach-Object { "   " + $_.Line.Trim() }
    if ($code -ne 0) { throw "Ghidra headless failed ($code), see $log" }
}

Step "baserom"
if (-not (Test-Path $Rom)) { throw "Missing $Rom. Put your own copy of the 1.8.20 iPad executable there (see README)." }
$sha = (Get-FileHash -Algorithm SHA1 $Rom).Hash.ToLower()
if ($sha -ne $ExpectedSha1) { throw "baserom SHA-1 $sha does not match $ExpectedSha1" }
Write-Host "   SHA-1 OK"
if (-not (Test-Path $Headless)) { throw "Ghidra not found at $Ghidra (set -Ghidra or GHIDRA_INSTALL_DIR)" }
New-Item -ItemType Directory -Force $Build | Out-Null

Step "RTTI, symbols, headers"
Py "$Repo\tools\rtti.py" $Rom "$Repo\config\rtti.txt"
Py "$Repo\tools\symtool.py" rtti $Repo $Rom
Py "$Repo\tools\symtool.py" check $Repo
Py "$Repo\tools\gen_headers.py" $Repo $Rom

if ($Reanalyze -and (Test-Path $Proj)) { Remove-Item -Recurse -Force $Proj }
if (-not (Test-Path "$Proj\RedAlert.gpr")) {
    New-Item -ItemType Directory -Force $Proj | Out-Null
    if ($SeedProject) {
        Step "copy seed project $SeedProject"
        $seedDir = Split-Path -Parent $SeedProject
        $seedName = [IO.Path]::GetFileNameWithoutExtension($SeedProject)
        Copy-Item "$seedDir\$seedName.gpr" "$Proj\RedAlert.gpr"
        Copy-Item -Recurse "$seedDir\$seedName.rep" "$Proj\RedAlert.rep"
    } else {
        Step "Ghidra import + auto-analysis (one time, several minutes)"
        Headless @($Proj, "RedAlert", "-import", $Rom, "-overwrite",
            "-scriptPath", "$Repo\tools\ghidra", "-preScript", "ImportOptions.java") "$Build\import.log"
    }
}

if (-not $NoExport) {
    Step "Ghidra: apply types + names, decompile everything (read-only: the analysed project is never changed)"
    Headless @($Proj, "RedAlert", "-process", "RA_ipad_1.8.20", "-noanalysis", "-readOnly",
        "-scriptPath", "$Repo\tools\ghidra",
        "-postScript", "RetryConventions.java",
        "-postScript", "ApplyTypes.java", "$Build\ghidra_types.h", "$Build\ghidra_offsets.tsv", "$Build\types_report.txt",
        "-postScript", "ApplySymbols.java", "$Repo\config\symbols.txt", "$Build\symbols_report.txt",
        "-postScript", "ExportLayout.java", "$Build\layout.txt",
        "-postScript", "ExportC.java", "$Build\export.txt", "$Timeout", "$Workers") "$Build\export.log"
}

Step "src/ and docs/progress.md"
Py "$Repo\tools\split.py" $Repo "$Build\export.txt"
Py "$Repo\tools\progress.py" $Repo "$Build\export.txt"
Write-Host "done." -ForegroundColor Green
