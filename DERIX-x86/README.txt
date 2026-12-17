DERIX / Windows x86 | Esric Lee | 2026-12-17
https://github.com/PalMusicFan/DERIX262

Extract DERIX86.zip. Keep DERIX.exe and rixfiltr.ax together.
Run DERIX.exe. No registration or hardware OPL is needed. The language
button next to About toggles English / 简体中文. F1 opens the key guide.
Open RIX files with Ctrl+O, append with Ctrl+A. Ctrl+L / Ctrl+S imports
or exports a playlist. One path per line, relative to the .lst folder.
Double-click to play. Use Left / Right to change tracks. Drag to seek.
Use the supplied x86 Native Tools build script in src to rebuild with
Visual Studio C++ and Windows SDK. The ZIP includes the third-party decoder. Its redistribution terms were not verified.

简体中文使用说明
完整解压 DERIX86.zip 后运行 DERIX.exe。程序默认英文，点 About 左侧的“中文”切换。
滤镜从程序目录加载，请勿替换为来源不明的文件。无需注册或安装声卡模拟器。
可用命令行传入多个 .rix 文件，或一个 .lst。支持中文文件名和空格。
Ctrl+O 打开或多选，Ctrl+A 追加，Ctrl+L 导入列表，Ctrl+S 导出。
导出 UTF-8 文本，每行一首。同目录仅写文件名，其他目录写完整路径。
导入兼容 UTF-8 和 GBK。DEMO.LST 是示例，未附音乐。删除列表项不会删原文件。
单曲沿用原版 0x388 次追加循环。多曲顺序循环，自动跳过无法解码的文件。
空格或 K 播放暂停，P 暂停，C 继续，S 停止，Home 重播，左右键切歌。
主键盘 1 至 9、0、减号控制 11 个声道，退格恢复全部，小键盘 +/- 调速，
Ctrl+0 恢复原速，Esc 退出。点击或拖动进度条定位。F1 显示帮助。

音频与限制
使用随附的 32 位 rixfiltr.ax 输出 PCM，再由 Windows waveOut 播放。
环绕声采用右声道 12 毫秒短延迟混音，和双 OPL3 音色有差异。
切换声道或调速时，程序生成临时 RIX 副本并重新解码，可能短暂停顿。
原曲不会被修改。曲目按整首解码到内存。保留原版 32767 字节上限，
另限制调整后的延时总量为 900000 单位，解码数据最大 180000000 字节。
使用标准 RIX 文件，非标准格式可能无法播放。仅打开可信文件。
本程序代码沿用 GPL v3 或更高版本。滤镜为单独提供的第三方二进制文件，
未核实其再分发许可。源码在 src 中，请在 x86 Native Tools 命令行运行 build.cmd。
