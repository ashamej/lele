# 乐乐声场 · Lele Pulse

纯 **Qt 6 (C++17 / Widgets / Multimedia)** 原生桌面音乐播放器客户端——零网页、零浏览器内核、零控制台黑框，双击即开。

界面基于 Stitch 设计系统（`.stitch/`），支持三套撞色主题、右侧搜索抽屉和波纹换肤。

## Studio Glass · 团队预览

[12 月 31 日开发简报](docs/2026-12-31.md) · [更新记录](CHANGELOG.md)

「二次元风」为可选的静态预设。打包后，将有权使用的 JPEG 图片放到可执行文件旁的 `wallpapers/anime.jpg`，再启动程序。首次导入时，应用会复制图片到当前用户的本地应用数据目录并自动选中。后续优先读取该副本。没有可用图片时不显示此选项。仓库不包含个人壁纸。

点击顶栏「壁纸」，在流光、草甸、专辑取色、本地图片和纯色之间切换。拖动滑杆可实时预览，取消会丢弃本次修改，保存后下次启动继续使用。图片以本地路径保存，文件不可用时自动回到流光。

流动速度调至零可固定画面。节能模式将动画目标帧率从约 24 降至约 12，最小化时停止刷新。模糊采用共享的降采样背景，滑杆数值表示近似采样间距。

设计参考 [TWallpaper](https://github.com/crashmax-dev/twallpaper)（MIT），草甸采用其示例四色。动画使用 Qt 原生绘制，无需浏览器、在线视频或第三方脚本。

## 主窗口与导航

- 顶栏用后退和前进按钮切换访问过的页面，搜索入口始终可见。
- 窗口宽度低于 1120 个逻辑像素时，侧栏从 204 收窄到 76。将鼠标停在图标或歌单色点上即可查看名称。
- 搜索抽屉默认收起。打开时覆盖内容区右侧，顶栏和播放栏保持原位。
- 预览版中，`Ctrl+K` 切换搜索，`Ctrl+F` 聚焦输入框，`Esc` 优先退出沉浸页或关闭搜索。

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
- `Ctrl+K` 切换右侧搜索抽屉，`Ctrl+F` 打开搜索
- `←` / `→`：快退 / 快进 5 秒
- `Ctrl+←` / `Ctrl+→`：上一曲 / 下一曲
