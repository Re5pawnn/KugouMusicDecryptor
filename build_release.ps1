param(
    [string]$Version = "1.0.0",
    [switch]$SkipCppBuild
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$solutionPath = Join-Path $root "kugoutest.sln"
$uiProjectPath = Join-Path $root "KugouDecryptor.UI\KugouDecryptor.UI.csproj"
$installerScriptPath = Join-Path $root "installer\KugouDecryptorSetup.iss"
$publishDir = Join-Path $root "build\publish"
$distDir = Join-Path $root "dist"

function Resolve-MSBuildPath {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) {
        throw "vswhere.exe not found: $vswhere"
    }

    $msbuild = & $vswhere -latest -requires Microsoft.Component.MSBuild -find "MSBuild\**\Bin\MSBuild.exe" | Select-Object -First 1
    if ([string]::IsNullOrWhiteSpace($msbuild)) {
        throw "MSBuild.exe not found by vswhere"
    }
    return $msbuild
}

if (-not $SkipCppBuild) {
    Write-Host "==> Building C++ decrypt core..." -ForegroundColor Cyan
    $msbuild = Resolve-MSBuildPath
    & $msbuild $solutionPath /t:Build /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145
}

$coreExe = Join-Path $root "x64\Release\kugoutest.exe"
if (-not (Test-Path $coreExe)) {
    throw "Missing decrypt core executable: $coreExe"
}

if (Test-Path $publishDir) {
    Remove-Item -LiteralPath $publishDir -Recurse -Force
}
New-Item -ItemType Directory -Path $publishDir -Force | Out-Null

Write-Host "==> Publishing WinForms UI..." -ForegroundColor Cyan
& dotnet publish $uiProjectPath `
    -c Release `
    -r win-x64 `
    --self-contained true `
    /p:PublishSingleFile=true `
    /p:IncludeNativeLibrariesForSelfExtract=true `
    /p:DebugType=None `
    /p:DebugSymbols=false `
    -o $publishDir

$wrappedCoreExe = Join-Path $publishDir "kugou_decrypt_cli.exe"
if (-not (Test-Path $wrappedCoreExe)) {
    throw "Publish output missing wrapped core: $wrappedCoreExe"
}

if (-not (Test-Path $installerScriptPath)) {
    throw "Installer script not found: $installerScriptPath"
}

$isccCandidates = @(
    (Join-Path ${env:ProgramFiles(x86)} "Inno Setup 6\ISCC.exe"),
    (Join-Path ${env:LOCALAPPDATA} "Programs\Inno Setup 6\ISCC.exe")
)
$isccFromPath = (Get-Command ISCC.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source -ErrorAction SilentlyContinue)
if (-not [string]::IsNullOrWhiteSpace($isccFromPath)) {
    $isccCandidates += $isccFromPath
}
$iscc = $isccCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if ([string]::IsNullOrWhiteSpace($iscc)) {
    throw "ISCC.exe not found. Checked: $($isccCandidates -join ', ')"
}

New-Item -ItemType Directory -Path $distDir -Force | Out-Null

Write-Host "==> Building installer..." -ForegroundColor Cyan
& $iscc "/DMyAppVersion=$Version" "/DSourceDir=$publishDir" "/DOutputDir=$distDir" $installerScriptPath

Write-Host ""
Write-Host "Build completed." -ForegroundColor Green
Write-Host "Publish folder: $publishDir"
Write-Host "Installer folder: $distDir"
