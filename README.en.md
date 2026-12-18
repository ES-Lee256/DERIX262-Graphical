[简体中文](README.md) · **English**

# DERIX262 Graphical

Play RIX music on Windows and Android, build playlists, drag the playhead to revisit a passage, or mute individual FM channels to hear how the percussion and melody fit together.

Esric Lee ported [PalMusicFan/DERIX262](https://github.com/PalMusicFan/DERIX262) to modern Windows, Windows 3.1 and Android.

## Releases · Choose a build

### Android 1.0

| APK | Minimum OS | CPU |
| --- | --- | --- |
| DERIX-1.0-Android12.apk | Android 12 | ARM64 |
| DERIX-1.0-Android7.apk | Android 7.0 | ARMv7, ARM64, x86, x86_64 |
| DERIX-1.0-Android4.apk | Android 4.0 | ARMv7, x86 (32-bit) |

Install one build. All three share an application ID. Use the overflow menu to switch languages. Select a folder to scan its subfolders and restore it on launch. Android 4 uses a built-in file browser and in-app seeking.

[Android sources and build instructions](Android/README.md)

### Windows

**For Windows 10 or 11, download `DERIX86.zip`.** The other two builds run inside Windows 3.1, on hardware or in an emulator.

| Release file | Target | Interface | Audio |
| --- | --- | --- | --- |
| `DERIX86.zip` | Windows x86, including 64-bit Windows with 32-bit app support | Starts in English. Click **中文** to switch | Bundled 32-bit `rixfiltr.ax`. No OPL hardware needed |
| `DERIXCN.EXE` | Simplified Chinese Windows 3.1 (Win16) | Simplified Chinese | OPL3 / YMF262 hardware or emulation |
| `derixen.EXE` | Windows 3.1 (Win16) | English | OPL3 / YMF262 hardware or emulation |

Choose one file under **Assets** on the [Releases page](https://github.com/ES-Lee256/DERIX262-Graphical/releases). Automatic **Source code** archives exclude the executables and decoder. Supply your own RIX tracks for all builds.

## Getting started

### Modern Windows

1. Extract all of `DERIX86.zip`. Keep the included `DERIX.exe` and `rixfiltr.ax` together. The [decoder](#decoder) needs no separate download or registration.
2. Start `DERIX.exe`. The language button next to **About** switches between English and Simplified Chinese without restarting playback.
3. Press **Ctrl+O** to select one or more RIX files. Click or drag the progress bar to seek. Double-click a track to play it.

<a id="decoder"></a>
#### Decoder source and version

[Palhero.net's DOS RIX music page](https://www.palhero.net/?p=373), published on May 30, 2009, describes the original package. If you have the archive, look for `rixfiltr.ax` in the `RIX解码器` folder. The `RIX` folder contains music.

The article describes system registration for other players. DERIX loads the filter beside the executable. **No system folder changes or regsvr32 commands are needed.** The tested build is Rix Source Filter (Async.) 1.5.0.0 for x86. [Checksum and attribution](COPYRIGHT.md#filter)

The x86 player decodes a whole track into memory and applies a short delay for stereo width. Changing tempo or muting channels can briefly interrupt playback while the player decodes a temporary copy. Your RIX file stays unchanged.

### Windows 3.1

Run the EXE for your language inside Windows 3.1. Enable OPL3 hardware or emulation and allow access to ports `388h–38Bh`. You can run an installed copy of Windows 3.1 in DOSBox-X. The Win16 builds use a small pitch offset between OPL3 channels for surround, so they sound different from the x86 player. Neither uses the AX filter.

## Playlists and controls

A single track repeats. Multiple tracks play in sequence and wrap back to the first track. **Open** and **Import** replace the queue. **Add** appends tracks. The meters show RIX volume commands for nine melodic channels or up to eleven channels in rhythm mode.

| Action | Keys |
| --- | --- |
| Open / add tracks | `Ctrl+O` / `Ctrl+A` |
| Import / export LST | `Ctrl+L` / `Ctrl+S` |
| Play or pause | `Space` or `K`. Use `P` to pause and `C` to resume |
| Previous / next track | `←` / `→` |
| Restart / stop / exit | `Home` / `S` / `Esc` |
| Toggle channels 1–11 | Number row `1` through `9`, `0`, `-`. Backspace enables all |
| Adjust / reset tempo | Keypad `+` and `-` / `Ctrl+0` |
| Play / remove selected track | With the list focused, `Enter` / `Delete`. Removal leaves the file on disk |
| Help | `F1` |

[DEMO.LST](DERIX-x86/DEMO.LST) shows the plain-text format. Use one filename or path per line without quotes or headers. Relative paths start in the playlist's directory. Export writes filenames for tracks in that folder and full paths for the rest.

```text
MUSIC1.RIX
PAL\MUSIC10.RIX
D:\MUSIC\MUSIC11.RIX
```

The x86 build exports UTF-8 and can also read GBK. Use ASCII DOS 8.3 paths to share lists with Win16, which supports up to 512 tracks. All builds accept individual RIX files up to 32,767 bytes.

## Source and builds

| Directory | Source and build files |
| --- | --- |
| [DERIX-x86](DERIX-x86/) | [DERIX.cpp](DERIX-x86/src/DERIX.cpp) · [build.cmd](DERIX-x86/src/build.cmd) |
| [DERIXCN](DERIXCN/) | [DERIXCN.C](DERIXCN/DERIXCN.C) · [DERIXCN.DEF](DERIXCN/DERIXCN.DEF) |
| [DERIXEN](DERIXEN/) | [derixen.c](DERIXEN/derixen.c) · [derixen.DEF](DERIXEN/derixen.DEF) |

**x86** Install Visual Studio C++ tools and the Windows SDK. From the repository root in an **x86 Native Tools Command Prompt**, run

```bat
DERIX-x86\src\build.cmd
```

The script creates `DERIX-x86\DERIX.exe` and leaves the root release build untouched. The filter is needed only at runtime. Place it next to the executable you run.

**Win16** In Turbo C++ for Windows 3.1, create a Windows Application project with the Large memory model and static runtime. Add the C and DEF files from one language directory. Compile as C with Borland extensions and inline assembly enabled, then choose **Build All**. Preserve CP936 for the Chinese source. See the [English](DERIXEN/README.TXT) and [Chinese](DERIXCN/README.TXT) build notes.

## License

The Windows ports retain the upstream [GPL-3.0-or-later](LICENSE) terms. See [Copyright and third-party notices](COPYRIGHT.md) for credits, modifications and the separate status of the decoder and music.
