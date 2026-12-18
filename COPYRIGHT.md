[简体中文说明](README.md) · [English guide](README.en.md)

# 版权与第三方声明 / Copyright and third-party notices

## DERIX262 Graphical

**Windows 移植与修改 / Windows port and modifications**  
Copyright © 2026 Esric Lee · 2026-12-17

本项目基于 [PalMusicFan/DERIX262](https://github.com/PalMusicFan/DERIX262)。上游文件头署名 **SDLPAL TEAM, 2004–2019**，并注明使用了 BSPAL 的 PlayRix C 源码。原程序还对 Pei-Cheng Tong 的 PlayRix 及 AdPlug、SDLPAL 的环绕声工作致谢。

Windows 版本加入窗口控件、声道控制界面、进度定位和 LST 列表。Win16 版使用 Windows 协作式计时与 OPL3 输出。x86 版加入运行时语言切换、DirectShow 滤镜加载和 Windows PCM 输出。

Based on [PalMusicFan/DERIX262](https://github.com/PalMusicFan/DERIX262). The upstream header credits **SDLPAL TEAM, 2004–2019** and BSPAL's C source for PlayRix. The original program also acknowledges Pei-Cheng Tong's PlayRix and the surround sound work of AdPlug and SDLPAL.

The Windows ports add a graphical interface, channel controls, seeking and LST playlists. Win16 uses cooperative Windows timing and OPL3 output. The x86 port adds runtime language switching, DirectShow filter loading and Windows PCM playback.

## GPL-3.0-or-later

上游源码文件头允许选择 GNU 通用公共许可证第 3 版或更新版本。本项目播放器代码沿用该许可。完整条款见 [LICENSE](LICENSE)。程序按现状提供，不附带适销性或特定用途适用性保证。

The upstream source header permits GNU GPL version 3 or any later version. The player code is distributed under those terms, without warranty, including implied warranties of merchantability or fitness for a particular purpose. See [LICENSE](LICENSE) for the full terms.

发布修改版时，请保留版权、许可及无担保声明，显著标明修改及日期。通过 GitHub 发布二进制时，请随附许可证，并在下载处提供同版完整对应源码和构建脚本的获取方式。参见 [GPL 第 4–6 节](LICENSE)。

When distributing modified versions, preserve the notices and identify modifications and their dates. For GitHub binary releases, include the license and provide access to the matching complete Corresponding Source, including build scripts, alongside the download. See sections 4–6 of [the GPL](LICENSE).

<a id="filter"></a>
## rixfiltr.ax

| 文件属性 / File metadata | 值 / Value |
| --- | --- |
| 名称 / Name | Rix Source Filter (Async.) |
| 版本 / Version | 1.5.0.0 · x86 |
| 版权字段 / Copyright field | Copyright (C) 2006 Lou Yihua, NLSDE, BUAA |
| SHA-256 | `4C3692718EBADDFBBD5E5A98DF20109AF73CD92738768F08B742568B9E21065A` |

使用说明参考[仙剑奇侠传英雄网《仙剑奇侠传 DOS》RIX 原音](https://www.palhero.net/?p=373)。上表来自本地测试文件，校验值仅供比对。该页面未明确说明滤镜的再分发条件。播放器的 GPL 声明不授予滤镜或音乐的额外权利。发行包 `DERIX86.zip` 含上述第三方滤镜。源码归档不含该滤镜，两个 Win16 版本也不依赖它。所有版本均不附带音乐。

Usage information comes from [Palhero.net's DOS RIX music page](https://www.palhero.net/?p=373). The metadata and checksum identify the local file tested. The page does not specify redistribution terms for the filter. The player license grants no additional rights to the filter or music. The x86 release archive `DERIX86.zip` includes the filter. Source archives exclude it, and neither Win16 build requires it. No music is bundled.

## Android 1.0

Android 移植与修改 / Android port and modifications © 2026 Esric Lee · 2026-12-18 · GPL-3.0-or-later

三个 Android 版本使用 Nuked OPL3 模拟 FM 合成。各工程在 jni 目录保留原始声明及许可文件。
All Android builds use Nuked OPL3 by Nuke.YKT (2013–2020), licensed under LGPL-2.1-or-later. See [Android sources](Android/) for the implementation and notices.
