// cestina-upozorneni.dll: mod, ktery pri startu hry zjisti, jestli na GitHubu nevysla novejsi cestina,
// a kdyz ano, ukaze oznameni Windows. Nic nestahuje ani nespousti: precte jen kratky textovy soubor s cislem verze.
// Nainstalovanou verzi cte z cestina-verze.txt vedle sebe (zapisuje ho instalator). Bez nej, bez site nebo pri
// jakekoli chybe neudela nic a hru nijak neovlivni.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#include <string>
#include <map>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")

static HMODULE g_self;
static std::wstring g_dir, g_url;
static const UINT WM_TRAY = WM_APP + 1;

static void logLine(const std::wstring& s) {
    std::wstring p = g_dir + L"cestina-upozorneni.log";
    HANDLE h = CreateFileW(p.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    std::wstring line = s + L"\r\n";
    int n = WideCharToMultiByte(CP_UTF8, 0, line.c_str(), (int)line.size(), nullptr, 0, nullptr, nullptr);
    std::string u(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, line.c_str(), (int)line.size(), u.data(), n, nullptr, nullptr);
    DWORD w; WriteFile(h, u.data(), (DWORD)u.size(), &w, nullptr);
    CloseHandle(h);
}

// "klic=hodnota" na radek; ostatni se ignoruje.
static std::map<std::string, std::string> parse(const std::string& text) {
    std::map<std::string, std::string> m;
    size_t i = 0;
    while (i < text.size()) {
        size_t e = text.find('\n', i); if (e == std::string::npos) e = text.size();
        std::string line = text.substr(i, e - i);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        size_t eq = line.find('=');
        if (eq != std::string::npos && eq > 0) m[line.substr(0, eq)] = line.substr(eq + 1);
        i = e + 1;
    }
    return m;
}

static bool readFile(const std::wstring& p, std::string& out) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    char buf[4096]; DWORD r = 0;
    BOOL ok = ReadFile(h, buf, sizeof buf, &r, nullptr);
    CloseHandle(h);
    if (!ok) return false;
    out.assign(buf, r);
    return true;
}

static std::wstring widen(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), w.data(), n);
    return w;
}

// Jen pevny tvar repa a tagu (pismena, cisla, - _ . /), aby se z cestina-verze.txt nedal udelat jiny dotaz.
static bool safePart(const std::string& s) {
    if (s.empty() || s.size() > 100) return false;
    for (char c : s) if (!(isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' || c == '/')) return false;
    return s.find("..") == std::string::npos;
}

static bool httpGet(const std::wstring& path, std::string& out) {
    bool ok = false;
    HINTERNET s = WinHttpOpen(L"cestina-upozorneni/1", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) return false;
    WinHttpSetTimeouts(s, 10000, 10000, 10000, 10000);
    HINTERNET c = WinHttpConnect(s, L"github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;
    if (r && WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr)) {
        DWORD code = 0, len = sizeof code;
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &len, WINHTTP_NO_HEADER_INDEX);
        if (code == 200) {
            char buf[2048]; DWORD got = 0;
            while (out.size() < 8192 && WinHttpReadData(r, buf, sizeof buf, &got) && got) out.append(buf, got);
            ok = !out.empty();
        }
    }
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return ok;
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_TRAY && (LOWORD(l) == NIN_BALLOONUSERCLICK || LOWORD(l) == WM_LBUTTONUP)) {
        ShellExecuteW(nullptr, L"open", g_url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        PostQuitMessage(0);
        return 0;
    }
    if (m == WM_TIMER) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, w, l);
}

static void notify(const std::wstring& title, const std::wstring& text) {
    WNDCLASSW wc{}; wc.lpfnWndProc = wndProc; wc.hInstance = g_self; wc.lpszClassName = L"CestinaUpozorneni";
    RegisterClassW(&wc);
    HWND h = CreateWindowW(wc.lpszClassName, L"", 0, 0, 0, 0, 0, nullptr, nullptr, g_self, nullptr);
    if (!h) return;
    NOTIFYICONDATAW n{}; n.cbSize = sizeof n; n.hWnd = h; n.uID = 1;
    n.uFlags = NIF_ICON | NIF_TIP | NIF_INFO | NIF_MESSAGE; n.uCallbackMessage = WM_TRAY;
    n.hIcon = LoadIconW(nullptr, IDI_INFORMATION); n.dwInfoFlags = NIIF_INFO;
    lstrcpynW(n.szTip, title.c_str(), ARRAYSIZE(n.szTip));
    lstrcpynW(n.szInfoTitle, title.c_str(), ARRAYSIZE(n.szInfoTitle));
    lstrcpynW(n.szInfo, text.c_str(), ARRAYSIZE(n.szInfo));
    if (!Shell_NotifyIconW(NIM_ADD, &n)) { logLine(L"oznameni se nepodarilo zobrazit"); DestroyWindow(h); return; }
    SetTimer(h, 1, 10 * 60 * 1000, nullptr); // ikona zmizi po 10 minutach, kdyz na ni nikdo neklikne
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    Shell_NotifyIconW(NIM_DELETE, &n);
    DestroyWindow(h);
}

static DWORD WINAPI worker(void*) {
    Sleep(20000); // at si hra nejdriv v klidu nahraje
    std::string local, remote;
    if (!readFile(g_dir + L"cestina-verze.txt", local)) return 0;
    auto L = parse(local);
    std::string repo = L["repo"], tag = L["tag"], ver = L["verze"], tools = L["nastroje"];
    if (!safePart(repo) || !safePart(tag) || ver.empty()) { logLine(L"cestina-verze.txt neuplny"); return 0; }
    g_url = L"https://github.com/" + widen(repo) + L"/releases/tag/" + widen(tag);
    if (!httpGet(L"/" + widen(repo) + L"/releases/download/" + widen(tag) + L"/cestina-data.txt", remote)) {
        logLine(L"nova verze se nedala zjistit (bez site?)");
        return 0;
    }
    auto R = parse(remote);
    std::string nver = R["verze"], ntools = R["nastroje"];
    logLine(L"nainstalovano " + widen(ver) + L", na GitHubu " + widen(nver));
    if (nver.empty() || nver.size() != ver.size() || nver <= ver) return 0; // verze RRRRMMDD-HHMM se porovnaji jako text
    bool newTools = !tools.empty() && !ntools.empty() && tools != ntools;
    std::wstring text = newTools
        ? L"Vyšla nová čeština GTA VI s novým instalátorem. Aktualizovat_Cestinu tentokrát NESTAČÍ. Stáhni celý nový zip z GitHubu, rozbal ho a spusť Instalovat_Cestinu. (Klikni sem.)"
        : L"Vyšla nová čeština GTA VI. Zavři hru a spusť Aktualizovat_Cestinu ve složce s češtinou.";
    logLine(newTools ? L"oznameni: novy instalator" : L"oznameni: nove texty");
    notify(L"Čeština GTA VI je zastaralá", text);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, void*) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    g_self = inst;
    DisableThreadLibraryCalls(inst);
    wchar_t p[MAX_PATH]; DWORD n = GetModuleFileNameW(inst, p, MAX_PATH);
    if (!n || n >= MAX_PATH) return TRUE;
    g_dir.assign(p, n);
    g_dir.erase(g_dir.find_last_of(L"\\/") + 1);
    HANDLE t = CreateThread(nullptr, 0, worker, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
    return TRUE;
}

#ifdef CESTINA_TEST
// Test bez hry: rundll32 cestina-upozorneni.dll,Test spusti kontrolu hned.
extern "C" __declspec(dllexport) void CALLBACK Test(HWND, HINSTANCE, LPSTR, int) { worker(nullptr); }
#endif
