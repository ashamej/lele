# 乐乐声场 · Lele Pulse

基于 `D:\IT\music` 原生 Qt 6 (C++17) 音乐播放器后端封装，并采用 Stitch 设计系统打造全新 React + TypeScript + Tailwind CSS 撞色前端的本地与在线一体音乐播放器。

## 核心特性

- **三套清新撞色主题 × 深/浅双模式（共 6 套视觉）**
  - 薄荷瓷白 × 珊瑚柿红 (`mint`)
  - 奶霜米白 × 群青青柠 (`ultramarine`)
  - 海盐冰蓝 × 蜜桃杏橙 (`seasalt`)
  - 支持点击圆点或深浅切换按钮触发**由点到面圆形波纹扩散动画**（View Transitions API + 同步撞色光晕环）。
- **右侧边缘抽屉滑块（本地曲库 ↔ 在线搜索）**
  - 常驻界面右侧边缘的竖向撞色拉手（支持 `Ctrl+K` 快捷收展），展开后顶部提供弹簧双态滑块，一键在「本地曲库」和「在线搜索」间切换，并附横向面板滑动动画。
- **完整复用 Qt 6 原生后端**
  - 本地曲库扫描、MP3 / FLAC / M4A 内嵌封面与元信息提取、Range 断点音频流、同名 `.lrc` 同步歌词自动编码识别、歌单增删改查与排序持久化。
  - 直连网易云音乐 / 酷我音乐 / QQ 音乐三家在线音源，支持音频与封面代理、自动重定向跟随以及 Edge CDP 网页登录。

## 目录结构

```text
lele/
├── .stitch/                 # Stitch 设计系统 (DESIGN.md)、元数据与生成的 HTML/PNG 设计稿
├── backend/                 # 复用自 D:\IT\music 的 Qt 6 C++ 后端 + HTTP API / 流代理服务
│   ├── src/server/          # ApiServer (QTcpServer REST + Range 流 + 在线代理 + 静态托管)
│   └── tests/unit/          # 核心单元测试 (test_core)
├── frontend/                # React + TypeScript + Vite + Tailwind CSS 全新前端
│   └── src/
│       ├── components/      # 侧栏、顶栏、侧边搜索抽屉滑块、播放控制栏、沉浸歌词页等
│       ├── hooks/           # useThemeRipple / useAudioPlayer / useLibrary / usePlaylists / useOnlineSearch
│       ├── pages/           # 本地曲库、在线发现、歌单详情
│       └── styles/          # 多撞色主题 CSS 变量与从 Stitch 提取的 style-guide.json
├── scripts/package/
│   └── deploy_windows.ps1   # Release 编译 + windeployqt 独立 exe 打包部署脚本
└── start.ps1                # 开发环境一键启动脚本
```

## 独立打包部署（windeployqt）

```powershell
powershell -ExecutionPolicy Bypass -File d:\IT\lele\scripts\package\deploy_windows.ps1
```

默认输出独立运行包至 `dist/lele_music/`（已加入 `.gitignore`），包含：
- `lele_music_server.exe`（双击默认自动打开浏览器访问 `http://127.0.0.1:18765`）
- 全部 Qt 6 / MinGW DLL 与 `tls / imageformats / platforms / styles` 插件
- 前端构建产物 `dist/`
- 便捷脚本 `启动乐乐声场.bat`

## 开发模式启动

```powershell
# 启动后端（自动托管 frontend/dist）
powershell -ExecutionPolicy Bypass -File d:\IT\lele\start.ps1

# 如需仅调试前端热更新
cd d:\IT\lele\frontend
npm run dev
```
