param(
    [string]$QtDir = "D:\Qt\6.10.0\mingw_64",
    [string]$MinGwDir = "D:\Qt\Tools\mingw1310_64",
    [string]$CMakeExe = "D:\Qt\Tools\CMake_64\bin\cmake.exe",
    [string]$NinjaExe = "D:\Qt\Tools\Ninja\ninja.exe",
    [string]$BuildDir = "d:\IT\lele\build",
    [string]$DeployDir = "d:\IT\lele\dist\LelePulse",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
$RepoRoot = Resolve-Path (Join-Path $PSScriptRoot "..\..")

if (-not $SkipBuild) {
    Write-Host "[1/4] 配置并编译 Release 版纯 Qt 6 桌面客户端 LelePulse.exe ..." -ForegroundColor Cyan
    $OldBuildPath = $env:PATH
    $env:PATH = "$MinGwDir\bin;$QtDir\bin;$OldBuildPath"
    try {
        & $CMakeExe -S $RepoRoot -B $BuildDir -G Ninja `
            -DCMAKE_MAKE_PROGRAM="$NinjaExe" `
            -DCMAKE_BUILD_TYPE=Release `
            -DCMAKE_PREFIX_PATH="$($QtDir -replace '\\','/')" `
            -DCMAKE_CXX_COMPILER="$($MinGwDir -replace '\\','/')/bin/g++.exe"
        if ($LASTEXITCODE -ne 0) { throw "CMake 配置失败" }

        & $CMakeExe --build $BuildDir --parallel
        if ($LASTEXITCODE -ne 0) { throw "Release 编译失败" }
    } finally {
        $env:PATH = $OldBuildPath
    }
} else {
    Write-Host "[1/4] 跳过编译，直接使用现有产物。" -ForegroundColor Cyan
}

$ExePath = Join-Path $BuildDir "LelePulse.exe"
if (-not (Test-Path $ExePath)) {
    throw "未找到可执行文件：$ExePath"
}

Write-Host "[2/4] 使用 windeployqt 收集 Qt 运行时依赖..." -ForegroundColor Cyan
if (Test-Path $DeployDir) {
    Remove-Item $DeployDir -Recurse -Force
}
New-Item -ItemType Directory -Path $DeployDir -Force | Out-Null
$DeployedExe = Join-Path $DeployDir "LelePulse.exe"
Copy-Item $ExePath $DeployedExe -Force

$WinDeployQt = Join-Path $QtDir "bin\windeployqt.exe"
$OldPath = $env:PATH
$env:PATH = "$MinGwDir\bin;$QtDir\bin;$OldPath"
try {
    & $WinDeployQt --release --compiler-runtime --no-translations --no-opengl-sw $DeployedExe
    if ($LASTEXITCODE -ne 0) { throw "windeployqt 执行失败" }
} finally {
    $env:PATH = $OldPath
}

Write-Host "[3/4] 校验并补齐 MinGW 运行库 / FFmpeg 多媒体库 / 关键插件..." -ForegroundColor Cyan
foreach ($dll in @("libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll")) {
    $src = Join-Path $MinGwDir "bin\$dll"
    $dst = Join-Path $DeployDir $dll
    if ((Test-Path $src) -and -not (Test-Path $dst)) {
        Copy-Item $src $dst -Force
    }
}

Get-ChildItem (Join-Path $QtDir "bin") -Filter "*.dll" -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -match "^(avcodec|avformat|avutil|swresample|swscale)-.*\.dll$" } |
    ForEach-Object {
        $dst = Join-Path $DeployDir $_.Name
        if (-not (Test-Path $dst)) { Copy-Item $_.FullName $dst -Force }
    }

foreach ($pluginDir in @("multimedia", "tls", "imageformats", "platforms", "styles")) {
    $srcDir = Join-Path $QtDir "plugins\$pluginDir"
    $dstDir = Join-Path $DeployDir $pluginDir
    if (Test-Path $srcDir) {
        New-Item -ItemType Directory -Path $dstDir -Force | Out-Null
        Get-ChildItem $srcDir -Filter "*.dll" | Where-Object { $_.Name -notmatch "d\.dll$" } | ForEach-Object {
            $target = Join-Path $dstDir $_.Name
            if (-not (Test-Path $target)) { Copy-Item $_.FullName $target -Force }
        }
    }
}

$totalBytes = (Get-ChildItem -Recurse -File $DeployDir | Measure-Object -Property Length -Sum).Sum
$totalMB = [Math]::Round($totalBytes / 1MB, 2)
$count = (Get-ChildItem -Recurse -File $DeployDir | Measure-Object).Count
Write-Host "[4/4] 独立桌面客户端打包完成！输出：$DeployedExe ($totalMB MB, $count 个文件)" -ForegroundColor Green
