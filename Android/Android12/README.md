# DERIX 1.0 · Android ARM64

Release · Android 12 or later · arm64-v8a · versionCode 4

1. **Select folder** grants the player read access to a music folder. It scans subfolders for .rix files without a 512-track folder cap. Select a track to play.
2. The player remembers the last selected folder. On a fresh launch it scans that tree again, selects the last track if present and stays paused.
3. The track list scrolls independently. Use the fixed controls for previous, play/pause, next, restart and stop. Tap the percentage to adjust tempo.
4. Use **⋮** to open or append individual tracks, import/export LST, refresh the folder, switch languages, open the mixer or view help and credits.
5. Android MediaSession provides background playback and system controls. Lock-screen visibility and scrubbing depend on the device and media notification settings.

## 中文使用说明

- 首次打开默认英文。在右上角 **⋮ → 简体中文** 切换，语言选择会保留。
- 点击 **选择文件夹**，在系统文件选择器中授权音乐目录。会递归扫描子目录并按路径排序，追加扩展名为 .rix 的文件，不区分大小写。同一文件 URI 重复扫描只添加一次。切歌时才读取文件，无法播放的条目会跳过。
- 自动记忆最后选择的一个文件夹。清除应用后台后再启动，会重新扫描该目录；若上次曲目仍在，会选中它并暂停。手动添加的其他目录、临时列表与移除操作不会自动保存，需要时请导出 LST。清除应用数据、卸载、目录移动或系统撤销权限后需重新选择。
- 上方操作依次为上一首、播放或暂停、下一首、重播、停止。拖动进度定位，点百分比调速，调速框内点百分比恢复原速。单曲沿用原版追加循环 0x388 次，多曲按顺序循环。
- 右上角菜单提供分轨、打开文件、添加文件、刷新文件夹、LST 导入导出、语言、帮助及关于。分轨显示 RIX 指令音量，旋律模式 9 路，节奏模式最多 11 路。
- 列表为每行一个文件名或路径。支持 UTF-8、GBK 导入。重复文件名导出为 Android URI，跨设备建议使用不同文件名。单个 RIX 上限 32767 字节。
- 锁屏、下拉通知与应用共用播放位置和速度。系统控制面板的展示由手机系统决定。切到桌面或锁屏时继续播放，从最近任务划掉应用时停止。
- 外接键盘支持空格/K、P/C、S、Home、左右键、主键盘数字及减号、退格、小键盘加减号、Ctrl+0、Ctrl+O/A/L/S、F1 和 Esc。

## 工程与许可

- src/Main.java：Android 原生界面、文件选择和列表导入导出。
- src/Player.java：持久化文件夹、后台扫描、播放队列与 AudioTrack。
- src/PlaybackService.java：媒体前台服务、MediaSession、通知、音频焦点。
- src/Engine.java、jni/player.c：保留 1.2 测试版的独立声道、环绕声及带时序缓冲的寄存器写入。
- 在 Android Studio 中打开工程，使用 JDK 17、Gradle 8.7、SDK 31、NDK 和 CMake。命令行可运行 gradle assembleDebug。交付 APK 由 SDK 与 NDK 工具直接构建并签名。未附带私钥、口令或 Gradle Wrapper。自行生成的调试包与正式版签名不同。

Based on [DERIX262](https://github.com/PalMusicFan/DERIX262). SDLPAL Team 2004–2019, PlayRix by BSPAL, AdPlug surround work. Android port by Esric Lee, 2026-12-18. GPL-3.0-or-later, see LICENSE.
[Nuked OPL3](https://github.com/nukeykt/Nuked-OPL3) 1.8 © 2013–2020 Nuke.YKT, LGPL-2.1-or-later, see jni/LICENSE.
