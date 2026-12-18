# DERIX Android 1.0

三个安装包使用同一应用 ID `net.esriclee.derix` 和正式签名。按设备选一个即可。版本号均为 1.0，内部版本码分别是 2、3、4。请先导出需要保留的列表，Android 可能拒绝从高版本码降级。

| APK | 最低系统 | CPU | 源码 |
| --- | --- | --- | --- |
| DERIX-1.0-Android12.apk | Android 12 / API 31 | ARM64 | [Android12](Android12/) |
| DERIX-1.0-Android7.apk | Android 7.0 / API 24 | ARMv7、ARM64、x86、x86_64 | [Android7](Android7/) |
| DERIX-1.0-Android4.apk | Android 4.0 / API 14 | ARMv7、x86（32 位） | [Android4](Android4/) |

## 操作

首次启动为英文，**⋮ → 简体中文** 切换语言。选择文件夹后，播放器递归扫描子目录内的 RIX 文件，重新启动时恢复最后授权的目录及曲目。应用数据被清除、权限撤销或目录迁移后需要重新选择。

播放栏保持固定。点曲名播放，点百分比调速，拖动时间轴定位。菜单提供分轨控制、打开或追加曲目、刷新、LST 导入导出、帮助和关于。单曲支持 32,767 字节以内的 RIX，不附音乐。所有版本使用 Nuked OPL3，不依赖 Windows AX 滤镜。

- **Android 12、7** 使用系统目录选择器和 MediaSession。锁屏控件以及是否显示可拖动进度条取决于系统。
- **Android 4** 使用内置文件浏览器和传统共享存储读写权限，支持保存 LST。通过 RemoteControlClient 提供旧版媒体控制，使用应用内进度条定位。旧机型可访问的 SD 卡目录因厂商而异。

## Build

Each directory is a separate Android project. Choose one APK for your device. Android 12 is the ARM64 build, Android 7 supports four ABIs, and Android 4 is for 32-bit ARMv7 or x86 devices. Android 4 uses a built-in file browser, legacy storage access and RemoteControlClient. Seek inside the app on older devices.

For a direct Windows build use JDK 17, Android SDK Build Tools 34.0.0, NDK r27c and platform 14, 24 or 31. Set `JAVA_HOME`, `ANDROID_HOME`, and `ANDROID_NDK_HOME`. For Android 4 also set `NDK16_HOME` to NDK r16b. Its API 14 sysroot and libraries are used with the newer Clang compiler.

```powershell
# Run from this directory. Pass 4, 7 or 12.
.\build.ps1 -Version 7
```

The output is an unsigned `build/package7/aligned.apk` for this example. Use your own signing key with apksigner. Use `-PlatformJar` for a nonstandard path to android.jar. To use the Android 4 Gradle project, first run `.\build.ps1 -Version 4 -NativeOnly` to generate its JNI libraries. No release credentials are included.

Each project has its own Java sources under `src/`, RIX engine and Nuked OPL3 under `jni/`, and license notices. The player is GPL-3.0-or-later. Nuked OPL3 is LGPL-2.1-or-later. See the project [copyright notices](../COPYRIGHT.md).
