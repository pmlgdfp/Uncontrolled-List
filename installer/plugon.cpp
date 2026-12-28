// plugon.exe: puts a plug-in in the vACC packages of this computer and switches it on in their profiles (.prf), or takes it out. Used by the quick installers.
//   plugon on|off|state "<file.dll>" "<EuroScope folder>" ...      every folder inside with a Plugins folder is a package
//   plugon do|undo|done "<file.recipe>" "<EuroScope folder>" ...  the same for tools that are files and lines of settings. A plug-in with a .recipe next to it gets it too
//   plugon running
//   plugon without "<name>*" "<EuroScope folder>" ...             takes the plug-ins with this name out of the profiles (their files stay where they are)
//   plugon top "<list.txt>" "<EuroScope folder>"                  the files of this list were installed: a copy that Windows keeps in VirtualStore would hide them, so it gets .before at the end of its name
// A recipe: "block NAME", "file X.dll name.txt" (this file goes next to X.dll), "lines X.dll settings.txt" ... "end" (lines for the top of that file), "ese" (the plug-in itself writes a block in the .ese),
//   "tail X.dll settings.txt" ... "end" (lines for the bottom of that file: the ones that have [sections]), "each X.dll settings.txt main.txt" ... "end" (the same lines for every [airport] of main.txt, at the bottom),
//   "drop X.dll settings.txt" ... "end" (lines of that file that stop counting: they stay there with // before them),
//   "swap General*.txt old line => new line" (in the EuroScope settings of the package), "whole Tags*.txt text => name.txt" (the files that have this text become this one), "made name" (a file of the package folder that somebody else makes; taken out with the rest), "only LPPC" (only in the package with this name)
// exit code: 0 done (state: this same file is there and on in every profile)   1 nothing to do (state: not in all of them)   2 no package found
//            3 the file is there, but no profile uses this package   5 cannot write   6 EuroScope is open   7 the complete plug-in is there and already has this tool
#include <windows.h>
#include <tlhelp32.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <vector>
typedef std::wstring W; typedef std::string S;
static bool rd(const W &p, S &o) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return false;
    const DWORD n = GetFileSize(h, 0); DWORD k = 0; o.assign(n == INVALID_FILE_SIZE ? 0 : n, 0); const bool ok = n != INVALID_FILE_SIZE && (!n || (ReadFile(h, &o[0], n, &k, 0) && k == n)); CloseHandle(h); return ok;
}
static bool wr(const W &p, const S &b) {                                // first in a new file, then in the place of the old one
    const W t = p + L".new"; HANDLE h = CreateFileW(t.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return false; DWORD k = 0; const bool ok = WriteFile(h, b.data(), (DWORD)b.size(), &k, 0) && k == b.size(); CloseHandle(h);
    if (!ok || !MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) { DeleteFileW(t.c_str()); return false; } return true;
}
static bool is(const W &p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static S low(S s) { for (char &c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static W base(const W &p) { const size_t i = p.find_last_of(L'\\'); return i == W::npos ? p : p.substr(i + 1); }
static W up(const W &p) { const size_t i = p.find_last_of(L'\\'); return i == W::npos ? L"" : p.substr(0, i); }
static S ansi(const W &w) { char b[1200]; const int n = WideCharToMultiByte(CP_ACP, 0, w.c_str(), -1, b, sizeof(b), 0, 0); return n > 0 ? S(b) : S(); }
static W wide(const S &s) { wchar_t b[1200]; const int n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), -1, b, 1200); return n > 0 ? W(b) : W(); }
static bool running() {
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return false; PROCESSENTRY32W e; e.dwSize = sizeof(e); bool r = false;
    for (BOOL k = Process32FirstW(s, &e); k && !r; k = Process32NextW(s, &e)) r = !lstrcmpiW(e.szExeFile, L"EuroScope.exe"); CloseHandle(s); return r;
}
// What a program without permission writes in Program Files, Windows keeps in %LOCALAPPDATA%\VirtualStore\Program Files (x86)\...  If EuroScope has a file there, that is the one it reads: both are changed
static W shadow(const W &p) {
    static W lo; if (lo.empty()) { wchar_t b[MAX_PATH]; lo = SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, b) == S_OK ? W(b) + L"\\VirtualStore" : W(L"-"); } return lo == L"-" || p.size() < 4 || p[1] != L':' ? W(L"?") : lo + p.substr(2);
}
static std::vector<W> both(const W &p) { std::vector<W> v(1, p); const W q = shadow(p); if (is(q)) v.push_back(q); return v; }
static void find(const W &d, const wchar_t *mask, int deep, std::vector<W> &o) {   // files with this ending
    WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((d + L"\\" + mask).c_str(), &f); if (h != INVALID_HANDLE_VALUE) { do if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) o.push_back(d + L"\\" + f.cFileName); while (FindNextFileW(h, &f)); FindClose(h); }
    if (deep <= 0) return; h = FindFirstFileW((d + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return; do if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && f.cFileName[0] != '.') find(d + L"\\" + f.cFileName, mask, deep - 1, o); while (FindNextFileW(h, &f)); FindClose(h);
}
static void packages(const W &root, std::vector<W> &o) {
    WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((root + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return;
    do if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && f.cFileName[0] != '.' && is(root + L"\\" + f.cFileName + L"\\Plugins")) o.push_back(root + L"\\" + f.cFileName); while (FindNextFileW(h, &f)); FindClose(h);
}
// a line of the profile: "Plugins<tab>Plugin3<tab>\LPPC\Plugins\X.dll" or "Plugins<tab>Plugin3Display0<tab>Standard ES radar screen"
struct Ln { int n; bool path; size_t num, numEnd; S v; };
static bool parse(const S &l, Ln &q) {
    static const char P[] = "Plugins\tPlugin"; if (l.compare(0, 14, P)) return false; size_t i = 14; q.num = i; q.n = 0; while (i < l.size() && l[i] >= '0' && l[i] <= '9') q.n = q.n * 10 + (l[i++] - '0'); q.numEnd = i; if (i == q.num || i >= l.size()) return false;
    q.path = l[i] == '\t'; if (!q.path && l.compare(i, 7, "Display")) return false; const size_t t = l.find('\t', i); if (t == S::npos) return false; size_t e = l.size(); while (e > t + 1 && (l[e - 1] == '\r' || l[e - 1] == '\n')) e--; q.v = l.substr(t + 1, e - t - 1); return true;
}
static S name(const S &p) { const size_t i = p.find_last_of("\\/"); return low(i == S::npos ? p : p.substr(i + 1)); }
// what: 1 on, 0 off, 2 only look.  -> 0 changed, 1 it is on (look) / nothing to do, 4 it is off (look), 5 cannot write, 7 the complete plug-in is there
static int prf(const W &p, const W &root, const W &dll, int what) {
    S t; if (!rd(p, t)) return 5; const S me = low(ansi(base(dll))); std::vector<S> L; for (size_t i = 0; i < t.size();) { const size_t e = t.find('\n', i); const size_t z = e == S::npos ? t.size() : e + 1; L.push_back(t.substr(i, z - i)); i = z; }
    const S nl = t.find("\r\n") != S::npos ? "\r\n" : "\n"; int mine = -1, top = -1, at = -1, set = -1; bool full = false; std::vector<S> D; std::vector<S> V;
    for (size_t i = 0; i < L.size(); i++) {
        Ln q; if (!L[i].compare(0, 9, "Settings\t")) { set = (int)i; const size_t k = L[i].find('\t', 9); if (k != S::npos) { size_t e = L[i].size(); while (e > k + 1 && (L[i][e - 1] == '\r' || L[i][e - 1] == '\n')) e--; V.push_back(L[i].substr(k + 1, e - k - 1)); } }
        if (!parse(L[i], q)) continue; at = (int)i; if (q.n > top) top = q.n;
        if (q.path) { const S n = name(q.v); if (me.back() == '*' ? !n.compare(0, me.size() - 1, me, 0, me.size() - 1) : n == me) mine = q.n; else if (!n.compare(0, 9, "lpfrtools") || n == "radar-tools.dll") full = true; V.insert(V.begin(), q.v); } else { bool h = false; for (const S &d : D) if (d == q.v) h = true; if (!h) D.push_back(q.v); }
    }
    if (what == 2) return mine >= 0 ? 1 : full ? 7 : 4;
    if (what == 0) {
        if (mine < 0) return 1; S o; for (const S &l : L) { Ln q; if (!parse(l, q)) { o += l; continue; } if (q.n == mine) continue; if (q.n < mine) { o += l; continue; } char b[12]; wsprintfA(b, "%d", q.n - 1); o += l.substr(0, q.num) + b + l.substr(q.numEnd); } return wr(p, o) ? 0 : 5;
    }
    if (mine >= 0) return 1; if (full) return 7;
    S path = ansi(dll); { const W c[2] = { up(p), root }; bool f = false; for (const S &v : V) { if (v.size() < 3 || v[0] != '\\') continue; for (const W &b : c) if (is(b + wide(v))) { const W pre = b + L"\\"; if (dll.size() > pre.size() && !lstrcmpiW(dll.substr(0, pre.size()).c_str(), pre.c_str())) path = ansi(dll.substr(b.size())); f = true; break; } if (f) break; } }   // written as the other ones: from the folder of the profile
    static const char SR[] = "Standard ES radar screen"; std::vector<S> E(1, SR); for (const S &d : D) if (d != SR) E.push_back(d); char b[40]; S add; wsprintfA(b, "Plugins\tPlugin%d\t", top + 1); add = b + path + nl; for (size_t i = 0; i < E.size(); i++) { wsprintfA(b, "Plugins\tPlugin%dDisplay%d\t", top + 1, (int)i); add += b + E[i] + nl; }
    if (at < 0) at = set; S o; if (at < 0) { o = t; if (!o.empty() && o.back() != '\n') o += nl; o += add; } else for (size_t i = 0; i < L.size(); i++) { o += L[i]; if ((int)i == at) { if (o.back() != '\n') o += nl; o += add; } } return wr(p, o) ? 0 : 5;
}
// ---- recipes
struct Rc { S block, only; std::vector<std::pair<S, S>> files; struct L { S dll, file, text, from; int kind; }; std::vector<L> lines; struct X { S mask, a, b; }; std::vector<X> swaps, whole; std::vector<S> made; bool ese = false, ok = false; W dir; };
static Rc recipe(const W &p) {
    Rc r; S t; if (!rd(p, t)) return r; r.dir = up(p); std::vector<S> v; for (size_t i = 0; i < t.size();) { size_t e = t.find('\n', i); if (e == S::npos) e = t.size(); size_t z = e; if (z > i && t[z - 1] == '\r') z--; v.push_back(t.substr(i, z - i)); i = e + 1; }
    for (size_t i = 0; i < v.size(); i++) {
        const size_t a = v[i].find(' '), b = a == S::npos ? a : v[i].find(' ', a + 1); const S k = v[i].substr(0, a), x = a == S::npos ? S() : v[i].substr(a + 1, b == S::npos ? S::npos : b - a - 1), y = b == S::npos ? S() : v[i].substr(b + 1);
        if (k == "block") { r.block = x; r.ok = true; } else if (k == "file") r.files.push_back({ x, y }); else if (k == "ese") r.ese = true; else if (k == "only") r.only = x; else if (k == "made") r.made.push_back(x); else if (k == "swap" || k == "whole") { const size_t q = y.find(" => "); if (q != S::npos) (k == "swap" ? r.swaps : r.whole).push_back({ x, y.substr(0, q), y.substr(q + 4) }); }
        else if (k == "lines" || k == "tail" || k == "each" || k == "drop") { Rc::L l; l.kind = k == "lines" ? 0 : k == "tail" ? 1 : k == "each" ? 2 : 3; l.dll = x; l.file = y; if (l.kind == 2) { const size_t q = y.find(' '); l.file = y.substr(0, q); if (q != S::npos) l.from = y.substr(q + 1); } while (++i < v.size() && v[i] != "end") l.text += v[i] + "\r\n"; r.lines.push_back(l); }
    } return r;
}
static const char KEEP[] = " (keep this block at the end of the file)";
static bool cut(S &t, const S &a, const S &b) {                          // takes out the block, whole lines
    const size_t i = t.find(a), j = i == S::npos ? i : t.find(b, i); if (j == S::npos) return false; size_t s = i; while (s && t[s - 1] != '\n') s--; size_t e = t.find('\n', j); e = e == S::npos ? t.size() : e + 1;
    if (!s && !t.compare(0, 3, "\xEF\xBB\xBF")) s = 3; if (!t.compare(i + a.size(), sizeof(KEEP) + 1, S(KEEP) + " +")) {   // the file did not end with a new line: take ours out too, or leave that to the block that comes next
        if (e >= t.size()) { if (s >= 2) s -= 2; } else { const size_t q = t.find(KEEP, e); if (q != S::npos) t.insert(q + sizeof(KEEP) - 1, " +"); }
    }
    t.erase(s, e - s); return true;
}
static S perAirport(const W &main, const S &x) {                         // the lines, for every [ICAO] of the settings file
    S t, o; if (!rd(main, t)) return o; std::vector<S> seen; for (size_t i = 0; i < t.size();) { size_t e = t.find('\n', i); if (e == S::npos) e = t.size(); if (t[i] == '[' && e - i >= 6 && t[i + 5] == ']') { const S a = t.substr(i, 6); bool h = false; for (const S &q : seen) if (q == a) h = true; if (!h) { seen.push_back(a); o += a + "\r\n" + x; } } i = e + 1; } return o;
}
// what: 1 do, 0 undo, 2 look. Counts what changed, what failed and what is missing
static void cook(const Rc &r, const W &pack, const W &root, int what, int &done, int &bad, int &miss, int &have) {
    const auto at = [&](const S &dll) { std::vector<W> f; find(pack, wide(dll).c_str(), 4, f); std::vector<W> d; for (const W &x : f) d.push_back(up(x)); return d; };
    for (const auto &q : r.files) for (const W &d : at(q.first)) for (const W &p : both(d + L"\\" + wide(q.second))) {
        const W k = p + L".before"; S n, o; if (!rd(r.dir + L"\\" + wide(q.second), n)) { bad++; continue; } const bool is_ = rd(p, o);
        if (what == 2) { if (is_ && o == n) have++; else miss++; } else if (what == 1) { if (is_ && o == n) continue; if (is_ && !is(k) && !CopyFileW(p.c_str(), k.c_str(), TRUE)) { bad++; continue; } if (wr(p, n)) done++; else bad++; }
        else if (is_ && o == n) { if (is(k)) { if (MoveFileExW(k.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) done++; else bad++; } else if (DeleteFileW(p.c_str())) done++; else bad++; }
    }
    const S out = "//" + r.block + "-OUT ";
    for (const auto &q : r.lines) if (q.kind == 3) for (const W &d : at(q.dll)) for (const W &p : both(d + L"\\" + wide(q.file))) {   // lines that stop counting
        S o, n; if (!rd(p, o)) continue; bool ch = false; for (size_t i = 0; i < o.size();) {
            size_t e = o.find('\n', i); e = e == S::npos ? o.size() : e + 1; S l = o.substr(i, e - i); i = e; const bool was = !l.compare(0, out.size(), out);
            if (what == 0) { if (was) { l.erase(0, out.size()); ch = true; } } else if (!was) { S t = l; while (!t.empty() && (t.back() == '\r' || t.back() == '\n' || t.back() == ' ' || t.back() == '\t')) t.pop_back(); if (!t.empty() && ("\r\n" + q.text).find("\n" + t + "\r\n") != S::npos) { l = out + l; ch = true; } }
            n += l;
        }
        if (what == 2) { if (ch) miss++; } else if (ch) { if (wr(p, n)) done++; else bad++; }
    }
    for (const auto &q : r.lines) if (q.kind != 3) for (const W &d : at(q.dll)) for (const W &p : both(d + L"\\" + wide(q.file))) {
        S o; rd(p, o); const S nm = "//" + r.block + (q.kind == 0 ? "" : q.kind == 1 ? "-POSITIONS" : "-AIRPORTS"), a = nm + "-START", b = nm + "-END", text = q.kind == 2 ? perAirport(both(d + L"\\" + wide(q.from)).back(), q.text) : q.text, blk = text + b + "\r\n"; if (text.empty()) continue;
        const bool h = o.find(a) != S::npos && o.find(blk) != S::npos;
        if (what == 2) { if (h) have++; else miss++; continue; } if (what == 1 && h) continue; S n = o; const bool c = cut(n, a, b); if (what == 0 && !c) continue;
        if (what == 1) { if (!q.kind) n.insert(n.compare(0, 3, "\xEF\xBB\xBF") ? 0 : 3, a + "\r\n" + blk); else { const bool nl = !n.empty() && n.back() != '\n'; n += (nl ? "\r\n" : "") + a + KEEP + (nl ? " +" : "") + "\r\n" + blk; } } if (n.empty() && what == 0 ? DeleteFileW(p.c_str()) != 0 : wr(p, n)) done++; else bad++;
    }
    std::vector<W> kept; const auto line = [](const S &t, const S &x) { size_t i = t.find(x); while (i != S::npos && ((i && t[i - 1] != '\n') || (i + x.size() < t.size() && t[i + x.size()] != '\r' && t[i + x.size()] != '\n'))) i = t.find(x, i + 1); return i; };
    for (const auto &q : r.swaps) {                                       // a line of the EuroScope settings: the file is kept in .before_NAME, and the line goes back on the way out
        std::vector<W> f; for (const W &d : both(pack + L"\\Settings")) find(d, wide(q.mask).c_str(), 1, f); for (const W &p : f) {
            const W k = p + L".before_" + wide(r.block); S o, b; if (!rd(p, o)) continue; const S &x = what == 0 ? q.b : q.a, &y = what == 0 ? q.a : q.b; const size_t i = line(o, x);
            if (what == 2) { if (i != S::npos) miss++; continue; }
            if (what == 0) { if (!rd(k, b)) continue; bool h = false; for (const W &z : kept) if (z == k) h = true; if (!h) kept.push_back(k); if (i == S::npos || line(b, y) == S::npos) continue; }
            else { if (i == S::npos) continue; if (!is(k) && !CopyFileW(p.c_str(), k.c_str(), TRUE)) { bad++; continue; } }
            o.replace(i, x.size(), y); if (wr(p, o)) done++; else bad++;
        }
    }
    for (const W &k : kept) if (!DeleteFileW(k.c_str())) bad++;
    for (const auto &q : r.whole) {
        std::vector<W> f; for (const W &d : both(pack + L"\\Settings")) find(d, wide(q.mask).c_str(), 1, f); S n; if (!rd(r.dir + L"\\" + wide(q.b), n)) { bad++; continue; }
        for (const W &p : f) { const W k = p + L".before_" + wide(r.block); S o; if (!rd(p, o)) continue; const bool h = o.find(q.a) != S::npos; if (what == 2) { if (h) miss++; } else if (what == 1) { if (!h) continue; if (CopyFileW(p.c_str(), k.c_str(), FALSE) && wr(p, n)) done++; else bad++; } else if (is(k)) { if (MoveFileExW(k.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) done++; else bad++; } }
    }
    for (const S &q : r.made) { const W p = pack + L"\\" + wide(q); if (what == 2) { if (is(p)) have++; else miss++; } else if (what == 0 && is(p)) { if (DeleteFileW(p.c_str())) done++; else bad++; } }
    if (r.ese && what == 0) { std::vector<W> f; for (const W &d : both(root)) find(d, L"*.ese", 0, f); for (const W &d : both(pack)) find(d, L"*.ese", 3, f); for (const W &p : f) { S o; if (!rd(p, o) || !cut(o, ";" + r.block + "-START", ";" + r.block + "-END")) continue; if (wr(p, o)) done++; else bad++; } }
}
static std::vector<W> profiles(const W &k) {                             // the profiles that use this package
    std::vector<W> f, g; for (const W &d : both(up(k))) find(d, L"*.prf", 0, f); const S tag = low("\\" + ansi(base(k)) + "\\"); for (const W &p : f) { S t; if (rd(p, t) && low(t).find(tag) != S::npos) g.push_back(p); } for (const W &d : both(k)) find(d, L"*.prf", 3, g); return g;
}
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    int c = 0; LPWSTR *v = CommandLineToArgvW(GetCommandLineW(), &c); if (c < 2) return 1; const W w = v[1]; if (w == L"running") return running() ? 6 : 0; if (c < 4) return 1; const bool only = w == L"do" || w == L"undo" || w == L"done", wo = w == L"without" || w == L"top"; const int what = w == L"on" || w == L"do" ? 1 : w == L"off" || w == L"undo" ? 0 : 2; const W src = v[2]; S bin; if (!wo && !rd(src, bin)) return 5;
    if (w == L"top") {
        S t; if (!rd(v[2], t)) return 5; W r = v[3]; while (!r.empty() && r.back() == L'\\') r.pop_back(); int d = 0, b = 0;
        for (size_t i = 0; i < t.size();) { size_t e = t.find('\n', i); if (e == S::npos) e = t.size(); size_t z = e; while (z > i && t[z - 1] == '\r') z--; if (z > i) { const W q = shadow(r + L"\\" + wide(t.substr(i, z - i))); if (is(q)) { if (MoveFileExW(q.c_str(), (q + L".before").c_str(), MOVEFILE_REPLACE_EXISTING)) d++; else b++; } } i = e + 1; } return b ? 5 : d ? 0 : 1;
    }
    std::vector<W> R, P; for (int i = 3; i < c; i++) { W r = v[i]; while (!r.empty() && r.back() == L'\\') r.pop_back(); if (r.empty() || !is(r)) continue; bool h = false; for (const W &q : R) if (!lstrcmpiW(q.c_str(), r.c_str())) h = true; if (!h) { R.push_back(r); packages(r, P); } } if (P.empty()) return 2;
    if (wo) { int d = 0, b = 0; for (const W &k : P) for (const W &p : profiles(k)) for (int i = 0; i < 9; i++) { const int s = prf(p, up(k), src, 0); if (s == 5) b++; if (s) break; d++; } return b ? 5 : d ? 0 : 1; }
    int done = 0, same = 0, prof = 0, bad = 0, full = 0, off = 0; W rp = src; if (!only) { const size_t i = rp.find_last_of(L'.'); if (i != W::npos) rp = rp.substr(0, i); rp += L".recipe"; } const Rc rc = recipe(rp); if (!rc.only.empty()) { std::vector<W> q; for (const W &k : P) if (!lstrcmpiW(base(k).c_str(), wide(rc.only).c_str())) q.push_back(k); P = q; if (P.empty()) return 2; }
    if (only) { int miss = 0, have = 0; for (const W &k : P) cook(rc, k, up(k), what, done, bad, miss, have); if (what == 2) return !miss && have ? 0 : 1; if (bad) return 5; if (what == 1) { int m = 0, h = 0, d = 0, b = 0; for (const W &k : P) cook(rc, k, up(k), 2, d, b, m, h); if (!h) return 2; } return done ? 0 : 1; }
    for (const W &k : P) {
        const W dll = k + L"\\Plugins\\" + base(src), root = up(k); const std::vector<W> g = profiles(k);
        S old; const bool has = rd(dll, old); int here = 0, hf = 0; for (const W &p : g) { const int s = prf(p, root, dll, 2); if (s == 7) hf++; else if (s == 1) here++; else if (s == 4) off++; prof++; } full += hf;
        if (what == 2) { if (!has || old != bin) off++; else if (here) same++; continue; }
        int m_ = 0, h_ = 0; if (rc.ok && what == 0) cook(rc, k, root, 0, done, bad, m_, h_);
        if (what == 0) { for (const W &p : g) { const int s = prf(p, root, dll, 0); if (s == 0) done++; else if (s == 5) bad++; } if (has) { if (DeleteFileW(dll.c_str())) done++; else bad++; } continue; }
        if (hf && hf == (int)g.size()) continue;                      // here everything is on already, in the complete plug-in
        if (!has || old != bin) { if (wr(dll, bin)) done++; else { bad++; continue; } } for (const W &p : g) { const int s = prf(p, root, dll, 1); if (s == 0) done++; else if (s == 5) bad++; }
        if (rc.ok) cook(rc, k, root, 1, done, bad, m_, h_);
    }
    if (what == 2) return prof && full == prof ? 7 : !off && same ? 0 : 1; if (bad) return 5; if (what == 1 && !prof) return 3; if (what == 1 && full == prof) return 7; return done ? 0 : 1;
}
