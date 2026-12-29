param(
    [string]$QtDir = "D:\Qt\6.10.0\mingw_64",
    [string]$MinGwDir = "D:\Qt\Tools\mingw1310_64",
    [string]$CMakeExe = "D:\Qt\Tools\CMake_64\bin\cmake.exe",
    [string]$NinjaExe = "D:\Qt\Tools\Ninja\ninja.exe",
    [string]$DeployDir = "",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"

$RepoRoot = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$BackendSrc = Join-Path $RepoRoot "backend"
$BuildDir = Join-Path $BackendSrc "build"
$FrontendDir = Join-Path $RepoRoot "frontend"
$FrontendDist = Join-Path $FrontendDir "dist"

if ([string]::IsNullOrWhiteSpace($DeployDir)) {
    $DeployDir = Join-Path $RepoRoot "dist\lele_music"
}

if (-not $SkipBuild) {
    Write-Host "[1/5] 编译 Release 版 Qt 6 后端服务..." -ForegroundColor Cyan
    $OldBuildPath = $env:PATH
    $env:PATH = "$MinGwDir\bin;$QtDir\bin;$OldBuildPath"
    try {
        & $CMakeExe -S $BackendSrc -B $BuildDir -G Ninja `
            -DCMAKE_MAKE_PROGRAM="$NinjaExe" `
            -DCMAKE_BUILD_TYPE=Release `
            -DCMAKE_PREFIX_PATH="$($QtDir -replace '\\','/')" `
            -DCMAKE_CXX_COMPILER="$($MinGwDir -replace '\\','/')/bin/g++.exe"
        if ($LASTEXITCODE -ne 0) { throw "CMake 配置失败" }

        & $CMakeExe --build $BuildDir --target lele_music_server --parallel
        if ($LASTEXITCODE -ne 0) { throw "Release 编译失败" }
    } finally {
        $env:PATH = $OldBuildPath
    }

    if (-not (Test-Path (Join-Path $FrontendDist "index.html"))) {
        Write-Host "[1.5/5] 未检测到 frontend/dist，正在执行前端构建..." -ForegroundColor Cyan
        Push-Location $FrontendDir
        try {
            npm run build
            if ($LASTEXITCODE -ne 0) { throw "前端构建失败" }
        } finally {
            Pop-Location
        }
    }
} else {
    Write-Host "[1/5] 跳过编译，直接使用现有产物。" -ForegroundColor Cyan
}

$ServerExe = Join-Path $BuildDir "lele_music_server.exe"
if (-not (Test-Path $ServerExe)) {
    throw "未找到后端可执行文件：$ServerExe"
}
if (-not (Test-Path (Join-Path $FrontendDist "index.html"))) {
    throw "未找到前端构建产物：$FrontendDist\index.html"
}

Write-Host "[2/5] 准备独立部署目录：$DeployDir" -ForegroundColor Cyan
if (Test-Path $DeployDir) {
    Remove-Item $DeployDir -Recurse -Force
}
New-Item -ItemType Directory -Path $DeployDir -Force | Out-Null
$DeployedExe = Join-Path $DeployDir "lele_music_server.exe"
Copy-Item $ServerExe $DeployedExe -Force

Write-Host "[3/5] 使用 windeployqt 收集 Qt 运行时依赖..." -ForegroundColor Cyan
$WinDeployQt = Join-Path $QtDir "bin\windeployqt.exe"
if (-not (Test-Path $WinDeployQt)) {
    throw "未找到 windeployqt.exe: $WinDeployQt"
}

$OldPath = $env:PATH
$env:PATH = "$MinGwDir\bin;$QtDir\bin;$OldPath"
try {
    & $WinDeployQt --release --compiler-runtime --no-translations --no-opengl-sw $DeployedExe
    if ($LASTEXITCODE -ne 0) { throw "windeployqt 执行失败" }
} finally {
    $env:PATH = $OldPath
}

Write-Host "[4/5] 校验并补齐 MinGW 运行库与 Qt 插件 (tls / imageformats / platforms / styles)..." -ForegroundColor Cyan
foreach ($dll in @("libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll")) {
    $src = Join-Path $MinGwDir "bin\$dll"
    $dst = Join-Path $DeployDir $dll
    if ((Test-Path $src) -and -not (Test-Path $dst)) {
        Copy-Item $src $dst -Force
    }
}

foreach ($pluginDir in @("tls", "imageformats", "platforms", "styles")) {
    $srcDir = Join-Path $QtDir "plugins\$pluginDir"
    $dstDir = Join-Path $DeployDir $pluginDir
    if (Test-Path $srcDir) {
        New-Item -ItemType Directory -Path $dstDir -Force | Out-Null
        Get-ChildItem $srcDir -Filter "*.dll" | Where-Object { $_.Name -notmatch "d\.dll$" } | ForEach-Object {
            $target = Join-Path $dstDir $_.Name
            if (-not (Test-Path $target)) {
                Copy-Item $_.FullName $target -Force
            }
        }
    }
}

Write-Host "[5/5] 打包前端静态资源并生成双击启动脚本..." -ForegroundColor Cyan
$DeployStaticDir = Join-Path $DeployDir "dist"
New-Item -ItemType Directory -Path $DeployStaticDir -Force | Out-Null
Copy-Item "$FrontendDist\*" $DeployStaticDir -Recurse -Force

$BatContent = "@echo off`r`ncd /d `"%~dp0`"`r`nstart `"`" `"%~dp0lele_music_server.exe`"`r`n"
[System.IO.File]::WriteAllText((Join-Path $DeployDir "启动乐乐声场.bat"), $BatContent, [System.Text.Encoding]::GetEncoding(936))

Write-Host "独立打包完成！输出目录：$DeployDir" -ForegroundColor Green
Write-Host "可直接双击：$DeployedExe 或 启动乐乐声场.bat" -ForegroundColor Green
