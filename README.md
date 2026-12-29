# 乐乐声场 · Lele Pulse

纯 **Qt 6 (C++17 / Widgets / Multimedia)** 原生桌面音乐播放器客户端——零网页、零浏览器内核、零控制台黑框，双击即开。

直接复用 `D:\IT\music\music_player` 全部原生后端能力，并基于 Stitch 设计系统（`.stitch/`）重新设计打造了清新独特的撞色界面、侧边可滑动搜索抽屉滑块与由点到面的圆形波纹主题切换动效。

## 核心特性

- **三套清新撞色主题 × 深/浅双模式（共 6 套视觉）**
  - 薄荷瓷白 × 珊瑚柿红 (`MintPersimmon`)
  - 奶霜米白 × 群青青柠 (`UltramarineLime`)
  - 海盐冰蓝 × 蜜桃杏橙 (`SeaSaltApricot`)
  - 自动持久化至系统配置（`QSettings`）。
- **由点到面圆形波纹主题切换动画 (`RippleTransitionOverlay`)**
  - 点击顶栏或沉浸页的深浅切换圆钮或撞色圆点时，以按钮中心为圆心，先以旧画面快照遮挡静默刷新底层新主题，再通过 `QPainterPath` 圆形挖空平滑向外扩散并附撞色光晕环。
- **右侧边缘可滑动抽屉滑块 (`SearchSlideDrawer`)**
  - 贴合界面右侧的竖向撞色拉手（支持 `Ctrl+K` / `Ctrl+F` 快捷收展），展开/收起带平滑弹性滑移动画。
  - 抽屉顶部内置双态弹簧滑动开关（`DualModeSwitch`），在「本地曲库」与「在线搜索」间一键切换；切换时下方搜索面板执行横向滑动过渡动画（`SlidingPanelStack`）。
- **沉浸式黑胶同步歌词与完整后端**
  - 完整复用本地曲库扫描、MP3 / FLAC / M4A 内嵌封面与元信息提取、同名 `.lrc` 歌词自动编码识别、歌单增删改查与排序持久化、网易云 / 酷我 / QQ 音乐三平台在线音源及 Edge 网页登录。
  - 底部悬浮圆角播放栏支持单击即跳进度条、播放模式循环、音量静音与队列弹窗；沉浸播放页配备黑胶圆盘露角封面、可点击跳转进度的同步歌词画布与队列切换。

## 目录结构

```text
lele/
├── .stitch/                  # Stitch 设计系统 (DESIGN.md)、元数据与生成的 HTML/PNG 设计稿
├── CMakeLists.txt            # Qt 6 原生客户端 (LelePulse) 与单元测试 (test_core) 构建配置
├── scripts/package/
│   └── deploy_windows.ps1    # Release 编译 + windeployqt + FFmpeg 独立客户端打包脚本
├── src/
│   ├── core/                 # 复用自 D:\IT\music：播放控制、歌单管理、LRC 歌词解析
│   ├── data/metadata/        # 复用自 D:\IT\music：曲目模型、本地曲库扫描与内嵌封面解析
│   ├── services/online/      # 复用自 D:\IT\music：网易云 / QQ / 酷我在线音源
│   ├── ui/
│   │   ├── dialogs/          # Edge CDP 网页登录窗口
│   │   ├── mainwindow/       # 主窗口组装、快捷键、浮动层调度与 --verify-ui 自检
│   │   ├── pages/            # 本地曲库、在线发现、歌单详情、沉浸黑胶歌词浮层
│   │   ├── theme/            # 三套撞色 × 双模式主题引擎与包豪斯几何封面生成
│   │   └── widgets/          # 矢量图标、波纹切换遮罩、右侧搜索抽屉滑块、导航/顶栏/底栏
│   └── utils/formatutils.h
└── tests/unit/test_core.cpp  # 核心单元测试
```

## 独立客户端打包部署（windeployqt）

```powershell
powershell -ExecutionPolicy Bypass -File d:\IT\lele\scripts\package\deploy_windows.ps1
```

默认输出独立运行包至 `dist/LelePulse/`（已加入 `.gitignore`），包含：
- `LelePulse.exe`（双击直接弹出原生窗口，无黑框、无需浏览器）
- 全部 Qt 6 / MinGW DLL、FFmpeg 多媒体解码 DLL 与 `multimedia / tls / imageformats / platforms / styles` 插件

## 常用快捷键

- `Space`：播放 / 暂停
- `Ctrl+K` / `Ctrl+F`：展开或收起右侧搜索抽屉
- `←` / `→`：快退 / 快进 5 秒
- `Ctrl+←` / `Ctrl+→`：上一曲 / 下一曲
