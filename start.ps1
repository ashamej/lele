param(
    [int]$Port = 18765,
    [switch]$NoOpen
)

$ErrorActionPreference = "Stop"
$RootDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ServerExe = Join-Path $RootDir "backend\build\lele_music_server.exe"
$StaticDir = Join-Path $RootDir "frontend\dist"

if (-not (Test-Path $ServerExe)) {
    throw "未找到后端可执行文件：$ServerExe，请先编译 backend。"
}
if (-not (Test-Path (Join-Path $StaticDir "index.html"))) {
    throw "未找到前端构建产物：$StaticDir\index.html，请先在 frontend 执行 npm run build。"
}

$env:PATH = "D:\Qt\Tools\mingw1310_64\bin;D:\Qt\6.10.0\mingw_64\bin;$env:PATH"
$argsList = @("--port", "$Port", "--static-dir", "$StaticDir")
if (-not $NoOpen) {
    $argsList += "--open"
}

Write-Host "正在启动 乐乐声场 (Lele Pulse) -> http://127.0.0.1:$Port" -ForegroundColor Cyan
& $ServerExe @argsList
