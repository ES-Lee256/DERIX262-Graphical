/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Modified by Esric Lee on 2026-12-17 for Windows: GUI, playlists and seeking. */
/************************************************************/
/*                                                          */
/*     DERIX262 IS AN OPEN SOURCE RIX PLAYER BASED ON       */
/*     THE C SOURCE OF PLAYRIX BY BSPAL.                    */
/*     SDLPAL TEAM, 2004-2019                               */
/*                                                          */
/************************************************************/

/*
// DERIX262 is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// Native x86 port. UTF-8 / Win32 Unicode / DirectShow source + waveOut.
#define UNICODE
#define _UNICODE
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <windowsx.h>
#include <dshow.h>
#include <commctrl.h>
#include <shellapi.h>
#include <wrl/client.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <array>
#include <algorithm>
#include <memory>
#include <cstdio>
#pragma comment(lib, "ole32")
#pragma comment(lib, "strmiids")
#pragma comment(lib, "winmm")
#pragma comment(lib, "comctl32")
#pragma comment(lib, "shell32")
#pragma comment(lib, "user32")
#pragma comment(lib, "gdi32")
#pragma comment(lib, "comdlg32")
#pragma comment(                                                                                                       \
    linker,                                                                                                            \
    "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='x86' publicKeyToken='6595b64144ccf1df' language='*'\"")
using namespace std;
using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;
static_assert(sizeof(void *) == 4, "Build for Win32");
using Bytes = vector<BYTE>;
bool cn;
#define T(en, zh) (cn ? L##zh : L##en)
#define OPENFILE 101
#define PLAYBTN 102
#define STOPBTN 103
#define RESTART 104
#define SLOWER 105
#define NORMAL 106
#define FASTER 107
#define ALLON 108
#define HELPBTN 109
#define FIRSTCH 110
#define WIDE 544
#define TALL 424
#define PREVBTN 121
#define NEXTBTN 122
#define ADDFILE 123
#define DELFILE 124
#define LOADLIST 125
#define SAVELIST 126
#define TRACKS 127
#define ABOUTBTN 128
#define PANEL RGB(192, 192, 192)
#define INK RGB(0, 0, 0)
#define PAPER RGB(255, 255, 255)
#define NIGHT RGB(0, 0, 64)
#define AQUA RGB(0, 255, 255)
#define TEAL RGB(0, 128, 128)
#define GRAY RGB(128, 128, 128)
#define LIME RGB(0, 255, 0)
static HWND mainWin;
static HBRUSH face;
static HINSTANCE appInst;

#define LANGBTN 129
#define ABOUTLABEL T("About", "关于")
#define DEFAULT_DIV 17000
int mus_time = DEFAULT_DIV;
const wchar_t keys[] = L"1234567890-";
const wchar_t *extra[6], *labels[9];
void lang()
{
    const wchar_t *a[] = {
        T("Open", "打开"),       T("Play", "播放"), T("Stop", "停止"), T("Restart", "重播"), L"-", L"100%", L"+",
        T("All on", "全部开启"), T("Help", "帮助")};
    const wchar_t *b[] = {T("Prev", "上一首"), T("Next", "下一首"), T("Add", "添加"),
                          T("Del", "移除"),    T("Import", "导入"), T("Export", "导出")};
    copy_n(a, 9, labels);
    copy_n(b, 6, extra);
}
HWND listBox;
vector<fs::path> songs;
#define countSongs int(songs.size())
int current = -1, drag, dragX;
DWORD totalTicks, position;
wstring trackName;
bool music_on, pause_flag, rix_stereo, filelen, modal;
int channel_vol[11];
unsigned mask = 2047;
bool running()
{
    return music_on && !pause_flag;
}
void refresh()
{
    auto label = [](int id, const wchar_t *s) {
        wchar_t old[48] = {};
        GetDlgItemText(mainWin, id, old, 48);
        if (wcscmp(old, s))
            SetDlgItemText(mainWin, id, s);
    };
    for (int i = 0; i < 9; i++)
        label(OPENFILE + i, labels[i]);
    for (int i = 0; i < 6; i++)
        label(PREVBTN + i, extra[i]);
    if (running())
        label(PLAYBTN, T("Pause", "暂停"));
    label(ABOUTBTN, ABOUTLABEL);
    label(LANGBTN, T("中文", "English"));
    InvalidateRect(mainWin, nullptr, FALSE);
    for (int i = 101; i <= 129; i++)
        if (i != TRACKS && GetDlgItem(mainWin, i))
            InvalidateRect(GetDlgItem(mainWin, i), nullptr, FALSE);
}
void notice(const wchar_t *s)
{
    modal = true;
    MessageBox(mainWin, s, L"DERIX", MB_OK | MB_ICONINFORMATION);
    modal = false;
}
const wchar_t repo[] = L"https://github.com/PalMusicFan/DERIX262";
HRESULT CALLBACK linkClick(HWND w, UINT m, WPARAM, LPARAM, LONG_PTR)
{
    if (m == TDN_HYPERLINK_CLICKED && (INT_PTR)ShellExecute(w, L"open", repo, nullptr, nullptr, SW_SHOWNORMAL) <= 32)
        MessageBox(w, repo, T("Could not open browser", "浏览器打开失败"), MB_OK);
    return S_OK;
}
void about()
{
    TASKDIALOGCONFIG cfg = {sizeof(cfg)};
    cfg.hwndParent = mainWin;
    cfg.dwFlags = TDF_ENABLE_HYPERLINKS;
    cfg.pszWindowTitle = T("About DERIX", "关于 DERIX");
    cfg.pszMainInstruction = L"DERIX   /   Windows x86";
    wstring body =
        T("Based on the open-source DERIX262 project on GitHub.", "本项目基于 GitHub 上的开源项目 DERIX262 构建。");
    body += wstring(L"\n<a href=\"") + repo + L"\">" + repo + L"</a>\n\n" +
            T("Author: Esric Lee\nCreated: December 17, 2026", "作者：Esric Lee\n制作日期：2026年12月17日");
    cfg.pszContent = body.c_str();
    cfg.pfCallback = linkClick;
    cfg.dwCommonButtons = TDCBF_OK_BUTTON;
    cfg.cxWidth = 275;
    modal = true;
    TaskDialogIndirect(&cfg, nullptr, nullptr, nullptr);
    modal = false;
}

const GUID sourceId = {0x85ebadf7, 0xcff0, 0x4d82, {0x9a, 0xcf, 0xe2, 0xd4, 0xb1, 0xd9, 0xe9, 0x5d}};
ComPtr<IClassFactory> factory;
bool initDecoder()
{
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileName(nullptr, exe, MAX_PATH);
    auto dll = fs::path(exe).parent_path() / L"rixfiltr.ax";
    HMODULE h = LoadLibraryEx(dll.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!h)
        return false;
    auto get = (HRESULT(WINAPI *)(REFCLSID, REFIID, void **))GetProcAddress(h, "DllGetClassObject");
    return get && SUCCEEDED(get(sourceId, IID_PPV_ARGS(&factory)));
}
struct Audio
{
    WAVEFORMATEX fmt{};
    Bytes pcm;
    vector<pair<DWORD, array<int, 11>>> levels;
    bool rhythm = false;
    DWORD ticks = 0;
};
Audio audio;
struct Temp
{
    fs::path path;
    ~Temp()
    {
        if (!path.empty())
            DeleteFile(path.c_str());
    }
    bool save(const Bytes &b)
    {
        GUID id;
        wchar_t name[64];
        if (FAILED(CoCreateGuid(&id)))
            return false;
        StringFromGUID2(id, name, 64);
        auto p = fs::temp_directory_path() / (wstring(name) + L".rix");
        HANDLE h = CreateFile(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY, nullptr);
        if (h == INVALID_HANDLE_VALUE)
            return false;
        path = p;
        DWORD n = 0;
        bool ok = WriteFile(h, b.data(), DWORD(b.size()), &n, nullptr) && n == b.size();
        CloseHandle(h);
        return ok;
    }
};
unsigned wordAt(const Bytes &b, size_t i)
{
    return b[i] | (unsigned(b[i + 1]) << 8);
}
bool decode(fs::path path, Audio &out)
try
{
    ifstream f(path, ios::binary | ios::ate);
    if (!f || f.tellg() < 16 || f.tellg() > 32767)
        return false;
    Bytes b(size_t(f.tellg()));
    f.seekg(0);
    if (!f.read((char *)b.data(), b.size()))
        return false;
    unsigned start = wordAt(b, 12), bank = wordAt(b, 8);
    if (wordAt(b, 0) != 0x55aa || start < 14 || start + 1 >= b.size() || bank >= b.size())
        return false;
    out.rhythm = b[2] != 0;
    array<int, 11> v;
    v.fill(127);
    out.levels.push_back({0, v});
    DWORD t = 0;
    bool end = false;
    double carry = 0;
    for (size_t j = start; j + 1 < b.size(); j += 2)
    {
        int op = b[j + 1], ch = op & 15, g = op >> 4;
        if (op == 128)
        {
            end = true;
            break;
        }
        if (g >= 9 && g <= 12)
        {
            if (ch > (out.rhythm ? 10 : 8))
            {
                b[j] = b[j + 1] = 0;
                continue;
            }
            if (g == 9 && bank + 64u * b[j] + 56 > b.size())
                return false;
            if (g == 11)
            {
                v[ch] = min(127, int(b[j]));
                out.levels.push_back({t, v});
            }
            if ((g == 12 || g == 11) && !(mask & (1 << ch)))
                b[j] = 0;
        }
        else
        {
            int delay = wordAt(b, j);
            if (delay >= 32768)
                return false;
            double exact = delay * double(mus_time) / DEFAULT_DIV + carry;
            int adjusted = delay ? clamp(int(exact + 0.5), 1, 32767) : 0;
            carry = exact - adjusted;
            b[j] = BYTE(adjusted);
            b[j + 1] = BYTE(adjusted >> 8);
            t += adjusted;
            if (t > 900000)
                return false;
        }
    }
    if (!end || !t)
        return false;
    out.ticks = t;
    Temp temp;
    if (!temp.save(b))
        return false;
    ComPtr<IBaseFilter> filter;
    ComPtr<IFileSourceFilter> file;
    ComPtr<IEnumPins> pins;
    ComPtr<IPin> pin;
    ComPtr<IAsyncReader> reader;
    if (FAILED(factory->CreateInstance(nullptr, IID_PPV_ARGS(&filter))) || FAILED(filter.As(&file)) ||
        FAILED(file->Load(temp.path.c_str(), nullptr)) || FAILED(filter->EnumPins(&pins)) ||
        pins->Next(1, &pin, nullptr) != S_OK || FAILED(pin.As(&reader)))
        return false;
    LONGLONG n = 0, av = 0;
    if (FAILED(reader->Length(&n, &av)) || n <= 44 || n > 180000000)
        return false;
    BYTE hdr[44];
    if (reader->SyncRead(0, 44, hdr) != S_OK || memcmp(hdr, "RIFF", 4) || memcmp(hdr + 8, "WAVEfmt ", 8) ||
        memcmp(hdr + 36, "data", 4))
        return false;
    memcpy(&out.fmt, hdr + 20, 16);
    auto &w = out.fmt;
    if (w.wFormatTag != 1 || w.nChannels != 2 || w.wBitsPerSample != 16 || w.nBlockAlign != 4 ||
        w.nSamplesPerSec < 8000 || w.nSamplesPerSec > 192000)
        return false;
    out.pcm.resize((n - 44) & ~3LL);
    for (int i = 0; i < int(out.pcm.size()); i += 32768)
    {
        int len = min(32768, int(out.pcm.size()) - i);
        if (reader->SyncRead(44 + i, len, out.pcm.data() + i) != S_OK)
            return false;
    }
    // The supplied filter outputs dual mono. Widen it with a short right-channel reflection.
    short *pcm = (short *)out.pcm.data();
    int frames = int(out.pcm.size() / 4), lag = w.nSamplesPerSec * 12 / 1000;
    for (int i = frames - 1; i >= lag; i--)
        pcm[2 * i + 1] = short((3 * pcm[2 * i + 1] + pcm[2 * (i - lag)]) / 4);
    return frames > 0;
}
catch (...)
{
    return false;
}

HWAVEOUT device;
WAVEHDR block;
DWORD origin;
int repeats;
void stop()
{
    if (device)
    {
        waveOutReset(device);
        waveOutUnprepareHeader(device, &block, sizeof block);
        waveOutClose(device);
        device = nullptr;
    }
    music_on = pause_flag = false;
    position = 0;
}
void updatePos()
{
    if (!device)
        return;
    MMTIME time = {};
    time.wType = TIME_SAMPLES;
    if (!waveOutGetPosition(device, &time, sizeof time))
    {
        DWORD n = time.wType == TIME_SAMPLES ? time.u.sample
                  : time.wType == TIME_BYTES ? time.u.cb / 4
                                             : MulDiv(time.u.ms, audio.fmt.nSamplesPerSec, 1000);
        position = min(totalTicks, origin + n);
    }
}
bool play(DWORD at = 0, bool pause = false)
{
    stop();
    if (!totalTicks)
        return false;
    origin = position = min(at, totalTicks - 1);
    block = {};
    block.lpData = (char *)audio.pcm.data() + origin * 4;
    block.dwBufferLength = (totalTicks - origin) * 4;
    if (waveOutOpen(&device, WAVE_MAPPER, &audio.fmt, 0, 0, CALLBACK_NULL) == 0)
    {
        if (pause)
            waveOutPause(device);
        if (!waveOutPrepareHeader(device, &block, sizeof block) && !waveOutWrite(device, &block, sizeof block))
        {
            music_on = true;
            pause_flag = pause;
            return true;
        }
    }
    stop();
    notice(T("Cannot open the Windows audio output.", "无法打开 Windows 音频输出。"));
    return false;
}
void pauseTo(bool on)
{
    if (device)
    {
        if (on)
            waveOutPause(device);
        else
            waveOutRestart(device);
        pause_flag = on;
    }
}
void showQueue()
{
    SendMessage(listBox, WM_SETREDRAW, FALSE, 0);
    SendMessage(listBox, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < countSongs; i++)
    {
        wstring line = (i == current ? L">  " : L"    ") + to_wstring(i + 1) + L"    " + songs[i].filename().wstring();
        SendMessage(listBox, LB_ADDSTRING, 0, (LPARAM)line.c_str());
    }
    SendMessage(listBox, LB_SETCURSEL, current, 0);
    SendMessage(listBox, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(listBox, nullptr, TRUE);
}
unsigned renderedMask = 2047;
int renderedTempo = DEFAULT_DIV;
void install(Audio &&a, int index)
{
    renderedMask = mask;
    renderedTempo = mus_time;
    stop();
    audio = move(a);
    current = index;
    repeats = 0;
    trackName = songs[current].filename().wstring();
    totalTicks = DWORD(audio.pcm.size() / 4);
    rix_stereo = audio.rhythm;
    filelen = true;
    showQueue();
    refresh();
}
bool choose(int index, int step = 1, vector<fs::path> *replace = nullptr)
{
    auto &q = replace ? *replace : songs;
    if (q.empty())
        return false;
    HCURSOR old = SetCursor(LoadCursor(nullptr, IDC_WAIT));
    for (int n = 0; n < int(q.size()); n++)
    {
        index = (index + int(q.size())) % int(q.size());
        Audio a;
        if (decode(q[index], a))
        {
            if (replace)
                songs = move(q);
            install(move(a), index);
            SetCursor(old);
            play();
            return true;
        }
        index += step;
    }
    SetCursor(old);
    if (!replace)
        stop();
    notice(T("No playable RIX tracks. Check the files and filter.", "未找到可播放的 RIX 曲目，请检查文件和解码器。"));
    return false;
}
void rebuild()
{
    KillTimer(mainWin, 2);
    if (!filelen)
        return;
    bool was = music_on, paused = pause_flag;
    pauseTo(true);
    updatePos();
    double ratio = double(position) / totalTicks;
    Audio a;
    if (decode(songs[current], a))
    {
        int loops = repeats;
        install(move(a), current);
        repeats = loops;
        renderedMask = mask;
        renderedTempo = mus_time;
        if (was)
            play(DWORD(ratio * totalTicks), paused);
    }
    else
    {
        mask = renderedMask;
        mus_time = renderedTempo;
        pauseTo(paused);
        notice(T("Cannot apply these settings.", "当前设置无法应用。"));
    }
}
wstring fromBytes(string line)
{
    if (line.rfind("\xef\xbb\xbf", 0) == 0)
        line.erase(0, 3);
    if (line.empty())
        return {};
    int cp = CP_UTF8, n = MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, line.data(), int(line.size()), nullptr, 0);
    if (!n)
    {
        cp = 936;
        n = MultiByteToWideChar(cp, 0, line.data(), int(line.size()), nullptr, 0);
    }
    wstring w(n, 0);
    MultiByteToWideChar(cp, 0, line.data(), int(line.size()), w.data(), n);
    return w;
}
bool readList(fs::path name, vector<fs::path> &q)
{
    ifstream in(name, ios::binary);
    if (!in)
        return false;
    string line;
    while (getline(in, line))
    {
        if (line.size() > 4096)
            return false;
        auto p = fromBytes(line);
        auto start = p.find_first_not_of(L" \r\t");
        if (start == wstring::npos)
            continue;
        p = p.substr(start, p.find_last_not_of(L" \r\t") - start + 1);
        fs::path item = (name.parent_path() / p).lexically_normal();
        if (_wcsicmp(item.extension().c_str(), L".rix"))
            return false;
        q.push_back(item);
    }
    return !q.empty() && !in.bad();
}
bool saveList(fs::path name)
{
    if (_wcsicmp(name.extension().c_str(), L".lst"))
        return false;
    ofstream out(name, ios::binary);
    if (!out)
        return false;
    for (auto &p : songs)
    {
        bool local = !_wcsicmp(p.parent_path().c_str(), name.parent_path().c_str());
        out << (local ? p.filename() : p).u8string() << "\r\n";
    }
    out.close();
    return !!out;
}
void openFiles(vector<fs::path> q, bool append = false)
{
    if (q.empty())
        return;
    if (q.size() == 1 && !_wcsicmp(q[0].extension().c_str(), L".lst"))
    {
        auto path = q.front();
        q.clear();
        if (!readList(path, q))
        {
            notice(T("Cannot read playlist.", "无法读取播放列表。"));
            return;
        }
    }
    if (append && !songs.empty())
    {
        songs.insert(songs.end(), q.begin(), q.end());
        showQueue();
    }
    else
        choose(0, 1, &q);
}
void browse(int id)
{
    bool save = id == SAVELIST, list = save || id == LOADLIST;
    if (save && songs.empty())
    {
        notice(T("Add tracks first.", "请先添加曲目。"));
        return;
    }
    vector<wchar_t> names(65535);
    OPENFILENAME of = {sizeof(of)};
    of.hwndOwner = mainWin;
    of.lpstrFile = names.data();
    of.nMaxFile = DWORD(names.size());
    of.lpstrFilter = list ? T("Playlist (*.lst)\0*.lst\0", "播放列表 (*.lst)\0*.lst\0")
                          : T("RIX music (*.rix)\0*.rix\0", "RIX 音乐 (*.rix)\0*.rix\0");
    of.lpstrDefExt = list ? L"lst" : L"rix";
    of.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY |
               (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST) | (list ? 0 : OFN_ALLOWMULTISELECT);
    modal = true;
    BOOL ok = save ? GetSaveFileName(&of) : GetOpenFileName(&of);
    modal = false;
    if (!ok)
    {
        if (CommDlgExtendedError())
            notice(T("File dialog error.", "文件对话框错误。"));
        return;
    }
    fs::path first(names.data());
    if (save)
    {
        if (!saveList(first))
            notice(T("Cannot write .lst file.", "无法写入 .lst 文件。"));
        return;
    }
    vector<fs::path> q;
    auto p = names.data() + wcslen(names.data()) + 1;
    if (!*p)
        q.push_back(first);
    else
        while (*p)
        {
            q.push_back(first / p);
            p += wcslen(p) + 1;
        }
    openFiles(move(q), id == ADDFILE);
}
void command(int id)
{
    if (modal || drag)
        return;
    int n = int(SendMessage(listBox, LB_GETCURSEL, 0, 0));
    switch (id)
    {
    case OPENFILE:
    case ADDFILE:
    case LOADLIST:
    case SAVELIST:
        browse(id);
        break;
    case LANGBTN:
        cn = !cn;
        lang();
        SetWindowText(mainWin, T("DERIX  |  RIX Player", "DERIX  |  RIX 音乐播放器"));
        break;
    case ABOUTBTN:
        about();
        break;
    case HELPBTN:
        notice(T("Ctrl+O  Open   Ctrl+A  Add   Ctrl+L / Ctrl+S  Import / Export\nSpace or K  Play / pause   P  Pause   "
                 "C  Resume\nS  Stop   Home  Restart   Left / Right  Change track\n1 to 9, 0, -  Channels   Backspace  "
                 "All on\nKeypad +/-  Tempo   Ctrl+0  Reset tempo\nDouble-click to play. Drag the bar to seek.\nDelete "
                 " Remove   Esc  Exit",
                 "Ctrl+O 打开    Ctrl+A 添加    Ctrl+L / Ctrl+S 导入 / 导出\n空格或 K 播放暂停    P 暂停    C 继续\nS "
                 "停止    Home 重播    左右方向键切歌\n1 到 9、0、减号切换声道    退格全部开启\n小键盘加减调速    "
                 "Ctrl+0 原速\n双击曲名播放，拖动进度条定位。\nDelete 移除    Esc 退出"));
        break;
    case TRACKS:
        if (n >= 0)
            choose(n);
        break;
    case DELFILE:
        if (n >= 0 && n < countSongs)
        {
            songs.erase(songs.begin() + n);
            if (current == n)
            {
                stop();
                filelen = false;
                totalTicks = 0;
                audio = {};
                current = -1;
                if (countSongs)
                    choose(n);
            }
            else if (n < current)
                current--;
            showQueue();
        }
        break;
    case PREVBTN:
        choose(current - 1, -1);
        break;
    case NEXTBTN:
        choose(current + 1);
        break;
    case PLAYBTN:
        if (!filelen)
            browse(OPENFILE);
        else if (!music_on)
            play();
        else
            pauseTo(!pause_flag);
        break;
    case STOPBTN:
        stop();
        break;
    case RESTART:
        if (filelen)
            play();
        else
            browse(OPENFILE);
        break;
    default:
        if (id == SLOWER)
            mus_time = min(65500, mus_time + 50);
        else if (id == FASTER)
            mus_time = max(8500, mus_time - 50);
        else if (id == NORMAL)
            mus_time = DEFAULT_DIV;
        else if (id == ALLON)
            mask = 2047;
        else if (id >= FIRSTCH && id < FIRSTCH + 11)
            mask ^= 1u << (id - FIRSTCH);
        else
            return;
        SetTimer(mainWin, 2, 170, nullptr);
    }
    refresh();
}
void pump()
{
    if (modal || drag || !running())
        return;
    updatePos();
    if (block.dwFlags & WHDR_DONE)
    {
        if (countSongs > 1)
            choose(current + 1);
        else if (repeats++ < 0x388)
            play();
        else
            stop();
        refresh();
        return;
    }
    DWORD t = DWORD(double(position) * audio.ticks / totalTicks);
    auto it = upper_bound(audio.levels.begin(), audio.levels.end(), t,
                          [](DWORD x, const auto &row) { return x < row.first; });
    if (it != audio.levels.begin())
    {
        auto &v = prev(it)->second;
        for (int i = 0; i < 11; i++)
            if (channel_vol[i] != v[i])
            {
                channel_vol[i] = v[i];
                InvalidateRect(GetDlgItem(mainWin, FIRSTCH + i), nullptr, FALSE);
            }
    }
    RECT r = {12, 12, 532, 84};
    InvalidateRect(mainWin, &r, FALSE);
}

static void box(HDC dc, int x, int y, int w, int h, COLORREF color)
{
    RECT r;
    HBRUSH b = CreateSolidBrush(color);
    SetRect(&r, x, y, x + w, y + h);
    FillRect(dc, &r, b);
    DeleteObject(b);
}
static void caption(HDC dc, int x, int y, int w, int h, const wchar_t *s, COLORREF color)
{
    RECT r;
    SetRect(&r, x, y, x + w, y + h);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawText(dc, s, -1, &r, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
}
static void iconDraw(HDC dc, int id, int x, int y)
{
    int k;
    switch (id)
    {
    case OPENFILE:
        box(dc, x - 11, y - 7, 22, 15, INK);
        box(dc, x - 11, y - 10, 10, 4, INK);
        box(dc, x - 10, y - 6, 20, 13, RGB(255, 255, 0));
        box(dc, x - 9, y - 3, 18, 2, RGB(128, 128, 0));
        break;
    case STOPBTN:
        box(dc, x - 8, y - 8, 16, 16, RGB(128, 0, 0));
        break;
    case PLAYBTN:
        if (running())
        {
            box(dc, x - 8, y - 9, 6, 18, NIGHT);
            box(dc, x + 2, y - 9, 6, 18, NIGHT);
        }
        else
            for (k = 0; k < 10; k++)
                box(dc, x - 7 + 2 * k, y - 9 + k, 2, 19 - 2 * k, RGB(0, 128, 0));
        break;
    case RESTART:
        box(dc, x - 10, y - 9, 3, 19, NIGHT);
        for (k = 0; k < 10; k++)
            box(dc, x + 8 - k * 3 / 2, y - 9 + k, 2, 19 - 2 * k, NIGHT);
        break;
    }
}
static void buttonFace(HDC dc, int id, int w, int h, int down, int focus)
{
    int d = down ? 2 : 0, n = id - FIRSTCH, k;
    wchar_t s[24];
    RECT r;
    COLORREF hi = down ? GRAY : PAPER, lo = down ? PAPER : GRAY;
    box(dc, 0, 0, w, h, INK);
    box(dc, 1, 1, w - 2, h - 2, hi);
    box(dc, 3, 3, w - 4, h - 4, lo);
    box(dc, 3, 3, w - 6, h - 6, PANEL);
    if (id == LANGBTN)
        caption(dc, d, d, w, h, T("中文", "English"), NIGHT);
    else if (id == ABOUTBTN)
    {
        caption(dc, d, d, w, h, ABOUTLABEL, NIGHT);
    }
    else if (id >= PREVBTN)
    {
        caption(dc, d, d, w, h, extra[id - PREVBTN], NIGHT);
    }
    else if (n >= 0)
    {
        int on = (mask >> n) & 1, vol = channel_vol[n];
        int active = filelen && (rix_stereo || n < 9);
        wsprintf(s, L"%d", n + 1);
        caption(dc, d, 4 + d, w, 18, s, INK);
        box(dc, 6 + d, 24 + d, w - 12, 38, NIGHT);
        for (k = 0; k < 7; k++)
            box(dc, 9 + d, 56 + d - k * 5, w - 18, 3,
                active && on && running() && vol * 7 > k * 127 ? (k >= 5 ? RGB(255, 255, 0) : LIME) : TEAL);
        wsprintf(s, L"%d", vol);
        caption(dc, d, 63 + d, w, 18, active ? s : L"--", INK);
        box(dc, 5 + d, 83 + d, w - 10, 19, on ? TEAL : RGB(128, 0, 0));
        caption(dc, 5 + d, 83 + d, w - 10, 19, on ? T("ON", "开") : T("OFF", "关"), PAPER);
        s[0] = keys[n];
        s[1] = 0;
        caption(dc, d, 103 + d, w, 19, s, NIGHT);
    }
    else if (id <= RESTART)
    {
        iconDraw(dc, id, w / 2 + d, 18 + d);
        caption(dc, d, 30 + d, w, 21, id == PLAYBTN && running() ? T("Pause", "暂停") : labels[id - OPENFILE], INK);
    }
    else
        caption(dc, d, d, w, h, labels[id - OPENFILE], INK);
    if (focus)
    {
        SetRect(&r, 4, 4, w - 4, h - 4);
        DrawFocusRect(dc, &r);
    }
}
static void drawControl(LPDRAWITEMSTRUCT item)
{
    int w = item->rcItem.right, h = item->rcItem.bottom;
    HDC mem = CreateCompatibleDC(item->hDC);
    HBITMAP bitmap = CreateCompatibleBitmap(item->hDC, w, h), old;
    if (mem && bitmap)
    {
        old = (HBITMAP)SelectObject(mem, bitmap);
        SelectObject(mem, GetStockObject(DEFAULT_GUI_FONT));
        buttonFace(mem, item->CtlID, w, h, item->itemState & ODS_SELECTED, item->itemState & ODS_FOCUS);
        BitBlt(item->hDC, 0, 0, w, h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
    }
    else
        buttonFace(item->hDC, item->CtlID, w, h, 0, 0);
    if (bitmap)
        DeleteObject(bitmap);
    if (mem)
        DeleteDC(mem);
}
static void panel(HDC dc)
{
    wchar_t s[96];
    int x = drag ? dragX : totalTicks ? (int)(500.0 * position / totalTicks) : 0;
    DWORD sec = (DWORD)((drag ? totalTicks * (double)x / 500.0 : position) / max(1UL, audio.fmt.nSamplesPerSec));
    DWORD end = (DWORD)((double)totalTicks / max(1UL, audio.fmt.nSamplesPerSec));
    box(dc, 12, 12, 520, 72, NIGHT);
    caption(dc, 18, 15, 350, 25,
            filelen ? trackName.c_str() : T("Open a RIX file or import a playlist", "打开乐曲或导入列表"), PAPER);
    wsprintf(s, L"%02lu:%02lu / %02lu:%02lu", sec / 60, sec % 60, end / 60, end % 60);
    caption(dc, 372, 15, 150, 25, s, AQUA);
    caption(dc, 17, 41, 110, 23,
            !filelen     ? T("READY", "就绪")
            : !music_on  ? T("STOPPED", "已停止")
            : pause_flag ? T("PAUSED", "已暂停")
                         : T("PLAYING", "播放中"),
            LIME);
    caption(dc, 129, 41, 190, 23,
            !filelen     ? L"rixfiltr.ax"
            : rix_stereo ? T("RIX Rhythm", "RIX 节奏模式")
                         : T("RIX Melody", "RIX 旋律模式"),
            AQUA);
    wsprintf(s, L"%d.%d%%", (int)(DEFAULT_DIV * 1000UL / mus_time / 10), (int)(DEFAULT_DIV * 1000UL / mus_time % 10));
    caption(dc, 325, 41, 100, 23, s, PAPER);
    caption(dc, 425, 41, 100, 23, T("Surround", "环绕声"), AQUA);
    box(dc, 22, 69, 500, 6, TEAL);
    if (totalTicks)
    {
        if (x)
            box(dc, 22, 69, x, 6, AQUA);
        box(dc, 18 + x, 65, 9, 14, PAPER);
        box(dc, 21 + x, 67, 3, 10, TEAL);
    }
    caption(dc, 305, 91, 125, 22, T("Tempo", "速度"), NIGHT);
    caption(dc, 12, 150, 340, 23, T("CHANNELS    0 - 127    Click to mute", "声道音量    0 - 127    单击静音"), NIGHT);
    wsprintf(s, L"%s   %d / %d", countSongs > 1 ? T("Repeat list", "顺序循环") : T("Repeat one", "单曲循环"),
             current + 1, countSongs);
    box(dc, 12, 304, 172, 28, PANEL);
    caption(dc, 12, 304, 172, 28, s, NIGHT);
}
static int makeButton(int id, int x, int y, int w, int h)
{
    wchar_t s[24];
    if (id == LANGBTN)
        lstrcpy(s, T("中文", "English"));
    else if (id == ABOUTBTN)
        lstrcpy(s, ABOUTLABEL);
    else if (id >= PREVBTN)
        lstrcpy(s, extra[id - PREVBTN]);
    else if (id >= FIRSTCH)
        wsprintf(s, L"Channel %d", id - FIRSTCH + 1);
    else
        lstrcpy(s, labels[id - OPENFILE]);
    return CreateWindow(L"BUTTON", s, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, x, y, w, h, mainWin, (HMENU)id,
                        appInst, NULL) != NULL;
}
static int controls(void)
{
    int k;
    for (k = 0; k < 4; k++)
        if (!makeButton(OPENFILE + k, 12 + 72 * k, 92, 68, 56))
            return 0;
    if (!makeButton(LANGBTN, 354, 150, 80, 23) || !makeButton(SLOWER, 303, 114, 33, 34) ||
        !makeButton(NORMAL, 338, 114, 61, 34) || !makeButton(FASTER, 401, 114, 33, 34) ||
        !makeButton(ALLON, 444, 92, 88, 27) || !makeButton(HELPBTN, 444, 121, 88, 27) ||
        !makeButton(ABOUTBTN, 444, 150, 88, 23))
        return 0;
    for (k = 0; k < 11; k++)
        if (!makeButton(FIRSTCH + k, 12 + k * 47, 174, 45, 126))
            return 0;
    if (!makeButton(PREVBTN, 186, 304, 61, 28) || !makeButton(NEXTBTN, 249, 304, 61, 28) ||
        !makeButton(ADDFILE, 312, 304, 46, 28) || !makeButton(DELFILE, 360, 304, 42, 28) ||
        !makeButton(LOADLIST, 404, 304, 64, 28) || !makeButton(SAVELIST, 470, 304, 64, 28))
        return 0;
    listBox =
        CreateWindow(L"LISTBOX", L"",
                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                     12, 336, 520, 78, mainWin, (HMENU)TRACKS, appInst, NULL);
    return listBox != NULL;
}

static int shortcut(MSG *m)
{
    int key = m->wParam, id = 0, scan = (int)(HIWORD(m->lParam) & 255);
    int repeat = (HIWORD(m->lParam) & 0x4000) != 0;
    HWND target;
    if (GetKeyState(VK_CONTROL) < 0)
    {
        if (key == 'O')
            id = OPENFILE;
        if (key == 'A')
            id = ADDFILE;
        if (key == 'L')
            id = LOADLIST;
        if (key == 'S')
            id = SAVELIST;
        if (key == '0')
            id = NORMAL;
    }
    else if (key == VK_TAB)
    {
        target = GetNextDlgTabItem(mainWin, GetFocus() == mainWin ? NULL : GetFocus(), GetKeyState(VK_SHIFT) < 0);
        if (target)
            SetFocus(target);
        return 1;
    }
    else if (key == VK_RETURN && m->hwnd != mainWin)
    {
        id = GetDlgCtrlID(m->hwnd);
    }
    else if (key == VK_ESCAPE)
    {
        SendMessage(mainWin, WM_CLOSE, 0, 0);
        return 1;
    }
    else if (key == VK_SPACE || key == 'K')
        id = PLAYBTN;
    else if (key == 'P')
    {
        if (running())
            id = PLAYBTN;
        else
            return 1;
    }
    else if (key == 'C')
    {
        if (pause_flag)
            id = PLAYBTN;
        else
            return 1;
    }
    else if (key == 'S')
        id = STOPBTN;
    else if (key == VK_LEFT)
        id = PREVBTN;
    else if (key == VK_RIGHT)
        id = NEXTBTN;
    else if (key == VK_DELETE && m->hwnd == listBox)
        id = DELFILE;
    else if (key == VK_HOME)
        id = RESTART;
    else if (key == VK_F1)
        id = HELPBTN;
    else if (key == VK_ADD || scan == 0x4E)
        id = FASTER;
    else if (key == VK_SUBTRACT || scan == 0x4A)
        id = SLOWER;
    else if (key == VK_BACK)
        id = ALLON;
    else if (scan >= 2 && scan <= 12)
        id = FIRSTCH + scan - 2;
    if (!id)
        return 0;
    if (!repeat || id == SLOWER || id == FASTER)
        command(id);
    return 1;
}

LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_TIMER:
        if (wp == 1)
            pump();
        else if (wp == 2 && !modal && !drag)
        {
            rebuild();
            refresh();
        }
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == TRACKS)
        {
            if (HIWORD(wp) == LBN_DBLCLK)
                command(TRACKS);
        }
        else if (HIWORD(wp) == BN_CLICKED)
            command(LOWORD(wp));
        return 0;
    case WM_LBUTTONDOWN:
        if (!totalTicks || GET_Y_LPARAM(lp) < 62 || GET_Y_LPARAM(lp) > 84 || GET_X_LPARAM(lp) < 15 ||
            GET_X_LPARAM(lp) > 530)
            break;
        drag = running() ? 2 : 1;
        pauseTo(true);
        SetCapture(w);
        [[fallthrough]];
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
        if (!drag)
            break;
        dragX = clamp(int(GET_X_LPARAM(lp)) - 22, 0, 500);
        if (msg == WM_LBUTTONUP)
        {
            bool paused = drag == 1;
            drag = 0;
            ReleaseCapture();
            play(DWORD(double(totalTicks) * dragX / 500), paused);
        }
        refresh();
        return 0;
    case WM_CAPTURECHANGED:
        if (drag == 2)
            pauseTo(false);
        drag = 0;
        return 0;
    case WM_DRAWITEM:
        drawControl((LPDRAWITEMSTRUCT)lp);
        return TRUE;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        HDC buf = CreateCompatibleDC(dc);
        auto b = CreateCompatibleBitmap(dc, WIDE, TALL);
        auto old = SelectObject(buf, b);
        SelectObject(buf, GetStockObject(DEFAULT_GUI_FONT));
        RECT r = {0, 0, WIDE, TALL};
        FillRect(buf, &r, face);
        panel(buf);
        BitBlt(dc, 0, 0, WIDE, TALL, buf, 0, 0, SRCCOPY);
        SelectObject(buf, old);
        DeleteObject(b);
        DeleteDC(buf);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_DESTROY:
        stop();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(w, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show)
{
    CoInitialize(nullptr);
    InitCommonControls();
    if (!initDecoder())
    {
        notice(L"Cannot load the x86 rixfiltr.ax beside DERIX.exe.\n请将原版 32 位 rixfiltr.ax 放在程序同一目录。");
        return 1;
    }
    appInst = instance;
    lang();
    WNDCLASS wc = {};
    wc.hInstance = instance;
    wc.lpfnWndProc = proc;
    wc.lpszClassName = L"DerixWin32";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = face = CreateSolidBrush(PANEL);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT r = {0, 0, WIDE, TALL};
    AdjustWindowRect(&r, style, FALSE);
    RegisterClass(&wc);
    mainWin = CreateWindow(wc.lpszClassName, L"DERIX  |  RIX Player", style, CW_USEDEFAULT, 0, r.right - r.left,
                           r.bottom - r.top, nullptr, nullptr, instance, nullptr);
    if (!mainWin || !controls())
        return 2;
    SendMessage(listBox, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    SetTimer(mainWin, 1, 50, nullptr);
    ShowWindow(mainWin, show);
    UpdateWindow(mainWin);
    int argc;
    auto argv = CommandLineToArgvW(GetCommandLine(), &argc);
    vector<fs::path> files;
    for (int i = 1; i < argc; i++)
    {
        fs::path p(argv[i]);
        if (!p.has_extension())
            p += L".rix";
        error_code ec;
        auto path = fs::absolute(p, ec);
        if (!ec)
            files.push_back(path);
    }
    LocalFree(argv);
    openFiles(move(files));
    MSG m;
    while (GetMessage(&m, nullptr, 0, 0) > 0)
    {
        if (m.message == WM_KEYDOWN && shortcut(&m))
            continue;
        TranslateMessage(&m);
        DispatchMessage(&m);
    }
    UnregisterClass(wc.lpszClassName, instance);
    DeleteObject(face);
    factory.Reset();
    CoUninitialize();
    return 0;
}
