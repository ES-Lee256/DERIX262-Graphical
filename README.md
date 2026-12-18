**简体中文** · [English](README.en.md)

# DERIX262 Graphical

在 Windows 和 Android 上播放 RIX 格式的 FM 音乐。你可以把曲目排成列表，拖动进度条重听一段旋律，也可以单独静音某个声道，听清鼓点或伴奏。

本项目由 Esric Lee 从 [PalMusicFan/DERIX262](https://github.com/PalMusicFan/DERIX262) 移植，支持现代 Windows、Windows 3.1 和 Android。

## Releases · 选哪个版本？

### Android

| 安装包 | 最低系统 | 处理器 |
| --- | --- | --- |
| DERIX-1.0-Android12.apk | Android 12 | ARM64 |
| DERIX-1.0-Android7.apk | Android 7.0 | ARMv7、ARM64、x86、x86_64 |
| DERIX-1.0-Android4.apk | Android 4.0 | ARMv7、x86（32 位） |

按设备选一个安装，三个版本共用应用 ID。首次启动默认为英文，在右上角菜单切换中文。选择文件夹后会扫描子目录，下次打开会恢复目录。Android 4 版使用内置文件浏览器，请在应用内拖动进度条。

[Android 源码与构建说明](Android/README.md)

### Windows

**在 Windows 10 或 11 上，下载 `DERIX86.zip`。** 只有在 Windows 3.1 真机或模拟环境中才需要另外两个版本。

| 发布文件 | 运行环境 | 界面 | 音频输出 |
| --- | --- | --- | --- |
| `DERIX86.zip` | Windows x86，亦可在支持 32 位程序的 64 位 Windows 上运行 | 默认英文，点击 **中文** 切换 | 包内附带 32 位 `rixfiltr.ax`，无需 OPL 声卡 |
| `DERIXCN.EXE` | 简体中文 Windows 3.1（Win16） | 简体中文 | OPL3 / YMF262 硬件或仿真 |
| `derixen.EXE` | Windows 3.1（Win16） | 英文 | OPL3 / YMF262 硬件或仿真 |

请在 [Releases](https://github.com/ES-Lee256/DERIX262-Graphical/releases) 的 **Assets** 中选择上表中的一个文件。自动生成的 **Source code** 压缩包用于编译，不含程序或解码器。所有版本均需自备 RIX 乐曲。

## 开始播放

### 现代 Windows

1. 完整解压 `DERIX86.zip`，将包内的 `DERIX.exe` 和 `rixfiltr.ax` 保留在同一目录。无需另行下载或注册[解码器](#decoder)。
2. 启动 `DERIX.exe`。点击 **About** 左边的 **中文** 即可切换语言，播放不会中断。
3. 按 **Ctrl+O** 选择一个或多个 `.rix` 文件。点击或拖动顶部进度条定位，双击列表中的曲名切歌。

<a id="decoder"></a>
#### 解码器来源与版本

[仙剑奇侠传英雄网《仙剑奇侠传 DOS》RIX 原音](https://www.palhero.net/?p=373)（2009 年 5 月 30 日）介绍了原资源包。若已有该包，请在解压后的 `RIX解码器` 文件夹中查找 `rixfiltr.ax`，乐曲则在 `RIX` 文件夹中。

原文介绍的是给其他播放器注册系统滤镜的方法。本程序直接加载 EXE 旁的滤镜，**不用复制到系统目录，也不用运行 regsvr32**。测试使用 Rix Source Filter (Async.) 1.5.0.0（x86）。[文件校验值与版权说明](COPYRIGHT.md#filter)

x86 版把整首曲目解码到内存，使用短延迟混音扩展立体声。调速或切换声道时会重新解码临时副本，可能短暂停顿，原始 RIX 不会改变。

### Windows 3.1

在 Windows 3.1 中运行对应语言的 EXE。请确保声卡或模拟器提供 OPL3，并允许程序访问 `388h–38Bh`。可在 DOSBox-X 中启动安装好的 Windows 3.1。此版直接控制 OPL3，使用双声道频率微调产生环绕效果，听感与 x86 版不同。两个 Win16 版本都不使用 AX 滤镜。

## 播放列表与快捷键

单曲默认循环，多曲按列表顺序播放，末曲结束后回到第一首。**打开**或**导入**会替换列表，保留现有曲目请用**添加**。列表里的音量条显示 RIX 声道音量指令，旋律模式使用 9 路，节奏模式最多使用 11 路。

| 操作 | 按键 |
| --- | --- |
| 打开 / 追加曲目 | `Ctrl+O` / `Ctrl+A` |
| 导入 / 导出 LST | `Ctrl+L` / `Ctrl+S` |
| 播放或暂停 | `空格` 或 `K`，亦可用 `P` 暂停、`C` 继续 |
| 上一首 / 下一首 | `←` / `→` |
| 重播 / 停止 / 退出 | `Home` / `S` / `Esc` |
| 切换第 1–11 声道 | 主键盘 `1` 至 `9`、`0`、`-`。退格键恢复全部 |
| 调速 / 恢复原速 | 小键盘 `+`、`-` / `Ctrl+0` |
| 播放 / 移除列表选中项 | 聚焦列表后按 `Enter` / `Delete`。移除不会删除磁盘文件 |
| 帮助 | `F1` |

[DEMO.LST](DERIX-x86/DEMO.LST) 是纯文本示例。每行一个文件名或路径，不加引号、不加标题。相对路径从列表所在目录算起。导出时，同目录曲目只写文件名，其他曲目写完整路径。

```text
MUSIC1.RIX
PAL\MUSIC10.RIX
D:\MUSIC\MUSIC11.RIX
```

x86 版导出 UTF-8，导入也兼容 GBK。与 Win16 共享列表时，建议用 ASCII 短文件名和 DOS 8.3 路径。Win16 列表上限 512 首。所有版本均支持最长 32,767 字节的单个 RIX 文件。

## 源码与构建

| 目录 | 源码与构建入口 |
| --- | --- |
| [DERIX-x86](DERIX-x86/) | [DERIX.cpp](DERIX-x86/src/DERIX.cpp) · [build.cmd](DERIX-x86/src/build.cmd) |
| [DERIXCN](DERIXCN/) | [DERIXCN.C](DERIXCN/DERIXCN.C) · [DERIXCN.DEF](DERIXCN/DERIXCN.DEF) |
| [DERIXEN](DERIXEN/) | [derixen.c](DERIXEN/derixen.c) · [derixen.DEF](DERIXEN/derixen.DEF) |

**x86**　安装 Visual Studio C++ 工具和 Windows SDK。在 **x86 Native Tools Command Prompt** 中进入仓库根目录，运行以下命令。

```bat
DERIX-x86\src\build.cmd
```

生成的程序是 `DERIX-x86\DERIX.exe`。编译时不需要 AX，运行时将滤镜放在生成的 EXE 旁。脚本不会覆盖根目录的发布文件。

**Win16**　使用 Turbo C++ for Windows 3.1，新建 Windows Application 项目，选择 Large 内存模型和静态运行库。加入同一语言目录下的 C、DEF 文件，以 C 模式启用 Borland 扩展和内嵌汇编，再执行 **Build All**。中文源码请保留 CP936 编码。详见[中文构建说明](DERIXCN/README.TXT)和[英文构建说明](DERIXEN/README.TXT)。

## 版权

Windows 移植版沿用上游的 [GPL-3.0-or-later](LICENSE)。[版权与第三方声明](COPYRIGHT.md) 列出了原作者、移植改动、滤镜及音乐的权利边界。
