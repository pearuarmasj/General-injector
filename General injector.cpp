// General injector.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "General injector.h"

#define MAX_LOADSTRING 100
#define CONFIG_FILE L"injector_config.ini"
#define MAX_PRESET_NAME 256

// Timer for auto-refresh (every 2 seconds)
static const UINT_PTR TIMER_ID_REFRESH = 1;
static const UINT REFRESH_INTERVAL_MS = 2000;

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

// UI Controls
HWND hProcessList;
HWND hDllPath;
HWND hBrowseDllBtn;
HWND hInjectBtn;
HWND hSavePresetBtn;
HWND hLoadPresetBtn;
HWND hPresetList;
HWND hDeletePresetBtn;
HWND hRefreshBtn;
HWND hAutoInjectCheck;

// Config structure
struct InjectorPreset {
    std::wstring name;
    std::wstring processName;
    std::wstring dllName;
};

std::vector<InjectorPreset> presets;

// Keep track of default preset name (persisted in config)
static std::wstring gDefaultPresetName;

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
void                CreateControls(HWND hWnd);
BOOL                GetAutoInjectState();
void                RefreshProcessList();
void                BrowseDll();
void                InjectDll();
void                SavePreset();
void                LoadPreset();
void                DeletePreset();
void                LoadPresetsFromFile();
void                SavePresetsToFile();
DWORD               GetProcessIdByName(const WCHAR* processName);
BOOL                InjectDllIntoProcess(DWORD processId, const WCHAR* dllPath);
void                AutoInjectOnStartup();
static void         UpdatePresetListBox();
static void         SetDefaultPresetByIndex(int index);
static bool         TryGetConfigPath(WCHAR* configPath, DWORD cchConfigPath);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: Place code here.

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_GENERALINJECTOR, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_GENERALINJECTOR));

    MSG msg;

    // Main message loop:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_GENERALINJECTOR));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_GENERALINJECTOR);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, 600, 550, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE: Processes messages for the main window.
//
//  WM_COMMAND  - process the application menu
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        CreateControls(hWnd);
        LoadPresetsFromFile();
        RefreshProcessList();
        // Start auto-refresh timer
        SetTimer(hWnd, TIMER_ID_REFRESH, REFRESH_INTERVAL_MS, NULL);
        AutoInjectOnStartup();
        break;
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // Parse the menu selections:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            case IDC_BROWSE_DLL:
                BrowseDll();
                break;
            case IDC_INJECT_BTN:
                InjectDll();
                break;
            case IDC_REFRESH_PROCESSES:
                RefreshProcessList();
                break;
            case IDC_SAVE_PRESET_BTN:
                SavePreset();
                break;
            case IDC_LOAD_PRESET_BTN:
                LoadPreset();
                break;
            case IDC_DELETE_PRESET_BTN:
                DeletePreset();
                break;
            case IDC_AUTO_INJECT:
                // Persist AutoInject checkbox state immediately
                SavePresetsToFile();
                break;
            default:
                // Handle notifications (e.g., double-click in preset list)
                if (LOWORD(wParam) == IDC_PRESET_LIST && HIWORD(wParam) == LBN_DBLCLK)
                {
                    int selIndex = (int)SendMessage(hPresetList, LB_GETCURSEL, 0, 0);
                    if (selIndex != LB_ERR && selIndex < (int)presets.size())
                    {
                        SetDefaultPresetByIndex(selIndex);
                        SavePresetsToFile();
                        MessageBoxW(NULL, L"Default preset set.", L"Info", MB_OK | MB_ICONINFORMATION);
                    }
                    return 0;
                }
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_TIMER:
        if (wParam == TIMER_ID_REFRESH)
        {
            RefreshProcessList();
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            // TODO: Add any drawing code that uses hdc here...
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_DESTROY:
        // Stop timer
        KillTimer(hWnd, TIMER_ID_REFRESH);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

// Create all UI controls
void CreateControls(HWND hWnd)
{
    // Process list label and listbox
    CreateWindowW(L"STATIC", L"Running Processes:", WS_VISIBLE | WS_CHILD,
        10, 10, 200, 20, hWnd, NULL, hInst, NULL);
    
    hProcessList = CreateWindowW(L"LISTBOX", NULL, 
        WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_SORT,
        10, 35, 560, 150, hWnd, (HMENU)IDC_PROCESS_LIST, hInst, NULL);

    // Refresh processes button
    hRefreshBtn = CreateWindowW(L"BUTTON", L"Refresh Processes",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        10, 195, 150, 30, hWnd, (HMENU)IDC_REFRESH_PROCESSES, hInst, NULL);

    // DLL path label and edit control
    CreateWindowW(L"STATIC", L"DLL Path (or DLL name in same directory):", 
        WS_VISIBLE | WS_CHILD,
        10, 235, 300, 20, hWnd, NULL, hInst, NULL);
    
    hDllPath = CreateWindowW(L"EDIT", L"", 
        WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
        10, 260, 450, 25, hWnd, (HMENU)IDC_DLL_PATH, hInst, NULL);

    // Browse button
    hBrowseDllBtn = CreateWindowW(L"BUTTON", L"Browse...",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        470, 260, 100, 25, hWnd, (HMENU)IDC_BROWSE_DLL, hInst, NULL);

    // Inject button
    hInjectBtn = CreateWindowW(L"BUTTON", L"Inject DLL",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        10, 295, 150, 35, hWnd, (HMENU)IDC_INJECT_BTN, hInst, NULL);

    // Auto-inject checkbox
    hAutoInjectCheck = CreateWindowW(L"BUTTON", L"Auto-inject on startup",
        WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
        170, 300, 200, 25, hWnd, (HMENU)IDC_AUTO_INJECT, hInst, NULL);

    // Preset management section
    CreateWindowW(L"STATIC", L"Saved Presets:", WS_VISIBLE | WS_CHILD,
        10, 345, 150, 20, hWnd, NULL, hInst, NULL);

    hPresetList = CreateWindowW(L"LISTBOX", NULL,
        WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
        10, 370, 560, 80, hWnd, (HMENU)IDC_PRESET_LIST, hInst, NULL);

    // Preset buttons
    hSavePresetBtn = CreateWindowW(L"BUTTON", L"Save Preset",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        10, 460, 120, 30, hWnd, (HMENU)IDC_SAVE_PRESET_BTN, hInst, NULL);

    hLoadPresetBtn = CreateWindowW(L"BUTTON", L"Load Preset",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        140, 460, 120, 30, hWnd, (HMENU)IDC_LOAD_PRESET_BTN, hInst, NULL);

    hDeletePresetBtn = CreateWindowW(L"BUTTON", L"Delete Preset",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        270, 460, 120, 30, hWnd, (HMENU)IDC_DELETE_PRESET_BTN, hInst, NULL);

    // Set default font for all controls
    HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    SendMessage(hProcessList, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hDllPath, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hBrowseDllBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hInjectBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hRefreshBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hSavePresetBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hLoadPresetBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hDeletePresetBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hPresetList, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(hAutoInjectCheck, WM_SETFONT, (WPARAM)hFont, TRUE);
}

// Get the current auto-inject checkbox state
BOOL GetAutoInjectState()
{
    return (SendMessage(hAutoInjectCheck, BM_GETCHECK, 0, 0) == BST_CHECKED);
}

// Refresh the process list
void RefreshProcessList()
{
    SendMessage(hProcessList, LB_RESETCONTENT, 0, 0);

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
        return;

    PROCESSENTRY32W pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32W);

    if (Process32FirstW(hSnapshot, &pe32))
    {
        do
        {
            WCHAR processInfo[512];
            swprintf_s(processInfo, L"%s (PID: %lu)", pe32.szExeFile, pe32.th32ProcessID);
            SendMessageW(hProcessList, LB_ADDSTRING, 0, (LPARAM)processInfo);
        } while (Process32NextW(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
}

// Browse for DLL file
void BrowseDll()
{
    OPENFILENAMEW ofn = { 0 };
    WCHAR szFile[MAX_PATH] = { 0 };

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetParent(hBrowseDllBtn);
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"DLL Files (*.dll)\0*.dll\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameW(&ofn))
    {
        SetWindowTextW(hDllPath, szFile);
    }
}

// Get process ID by name
DWORD GetProcessIdByName(const WCHAR* processName)
{
    DWORD processId = 0;
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
        return 0;

    PROCESSENTRY32W pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32W);

    if (Process32FirstW(hSnapshot, &pe32))
    {
        do
        {
            if (_wcsicmp(pe32.szExeFile, processName) == 0)
            {
                processId = pe32.th32ProcessID;
                break;
            }
        } while (Process32NextW(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    return processId;
}

// Inject DLL into process
BOOL InjectDllIntoProcess(DWORD processId, const WCHAR* dllPath)
{
    // Open the target process
    HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processId);
    if (!hProcess)
    {
        return FALSE;
    }

    // Get full path of DLL
    WCHAR fullPath[MAX_PATH];
    if (!GetFullPathNameW(dllPath, MAX_PATH, fullPath, NULL))
    {
        CloseHandle(hProcess);
        return FALSE;
    }

    // Allocate memory in target process
    SIZE_T pathSize = (wcslen(fullPath) + 1) * sizeof(WCHAR);
    LPVOID pRemotePath = VirtualAllocEx(hProcess, NULL, pathSize, 
        MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    
    if (!pRemotePath)
    {
        CloseHandle(hProcess);
        return FALSE;
    }

    // Write DLL path to target process memory
    if (!WriteProcessMemory(hProcess, pRemotePath, fullPath, pathSize, NULL))
    {
        VirtualFreeEx(hProcess, pRemotePath, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }

    // Get address of LoadLibraryW
    HMODULE hKernel32 = GetModuleHandleW(L"kernel32.dll");
    LPVOID pLoadLibraryW = (LPVOID)GetProcAddress(hKernel32, "LoadLibraryW");

    if (!pLoadLibraryW)
    {
        VirtualFreeEx(hProcess, pRemotePath, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }

    // Create remote thread to load DLL
    HANDLE hThread = CreateRemoteThread(hProcess, NULL, 0,
        (LPTHREAD_START_ROUTINE)pLoadLibraryW, pRemotePath, 0, NULL);

    if (!hThread)
    {
        VirtualFreeEx(hProcess, pRemotePath, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }

    // Wait for thread to complete
    WaitForSingleObject(hThread, INFINITE);

    // Cleanup
    CloseHandle(hThread);
    VirtualFreeEx(hProcess, pRemotePath, 0, MEM_RELEASE);
    CloseHandle(hProcess);

    return TRUE;
}

// Inject DLL button handler
void InjectDll()
{
    // Get selected process
    int selIndex = (int)SendMessage(hProcessList, LB_GETCURSEL, 0, 0);
    if (selIndex == LB_ERR)
    {
        MessageBoxW(NULL, L"Please select a process first.", L"Error", MB_OK | MB_ICONERROR);
        return;
    }

    WCHAR processText[512];
    SendMessageW(hProcessList, LB_GETTEXT, selIndex, (LPARAM)processText);

    // Extract process name (before " (PID:")
    WCHAR processName[256] = { 0 };
    WCHAR* pidPos = wcsstr(processText, L" (PID:");
    if (pidPos)
    {
        size_t len = pidPos - processText;
        wcsncpy_s(processName, processText, len);
    }
    else
    {
        wcscpy_s(processName, processText);
    }

    // Get DLL path
    WCHAR dllPath[MAX_PATH];
    GetWindowTextW(hDllPath, dllPath, MAX_PATH);

    if (wcslen(dllPath) == 0)
    {
        MessageBoxW(NULL, L"Please enter a DLL path.", L"Error", MB_OK | MB_ICONERROR);
        return;
    }

    // Check if DLL path is just a filename (not a full path)
    WCHAR fullDllPath[MAX_PATH];
    if (PathIsRelativeW(dllPath))
    {
        // Get current directory
        WCHAR exePath[MAX_PATH];
        GetModuleFileNameW(NULL, exePath, MAX_PATH);
        PathRemoveFileSpecW(exePath);
        PathCombineW(fullDllPath, exePath, dllPath);
    }
    else
    {
        wcscpy_s(fullDllPath, dllPath);
    }

    // Check if DLL exists
    if (!PathFileExistsW(fullDllPath))
    {
        WCHAR errorMsg[512];
        swprintf_s(errorMsg, L"DLL file not found: %s", fullDllPath);
        MessageBoxW(NULL, errorMsg, L"Error", MB_OK | MB_ICONERROR);
        return;
    }

    // Get process ID
    DWORD processId = GetProcessIdByName(processName);
    if (processId == 0)
    {
        MessageBoxW(NULL, L"Failed to find process.", L"Error", MB_OK | MB_ICONERROR);
        return;
    }

    // Inject DLL
    if (InjectDllIntoProcess(processId, fullDllPath))
    {
        WCHAR successMsg[512];
        swprintf_s(successMsg, L"Successfully injected %s into %s!", dllPath, processName);
        MessageBoxW(NULL, successMsg, L"Success", MB_OK | MB_ICONINFORMATION);
    }
    else
    {
        MessageBoxW(NULL, L"Failed to inject DLL. Make sure you have sufficient privileges.", 
            L"Error", MB_OK | MB_ICONERROR);
    }
}

// Save preset
void SavePreset()
{
    // Get selected process
    int selIndex = (int)SendMessage(hProcessList, LB_GETCURSEL, 0, 0);
    if (selIndex == LB_ERR)
    {
        MessageBoxW(NULL, L"Please select a process first.", L"Error", MB_OK | MB_ICONERROR);
        return;
    }

    WCHAR processText[512];
    SendMessageW(hProcessList, LB_GETTEXT, selIndex, (LPARAM)processText);

    // Extract process name
    WCHAR processName[256] = { 0 };
    WCHAR* pidPos = wcsstr(processText, L" (PID:");
    if (pidPos)
    {
        size_t len = pidPos - processText;
        wcsncpy_s(processName, processText, len);
    }
    else
    {
        wcscpy_s(processName, processText);
    }

    // Get DLL path
    WCHAR dllPath[MAX_PATH];
    GetWindowTextW(hDllPath, dllPath, MAX_PATH);

    if (wcslen(dllPath) == 0)
    {
        MessageBoxW(NULL, L"Please enter a DLL path.", L"Error", MB_OK | MB_ICONERROR);
        return;
    }

    // Get just the DLL filename (not full path) for storage
    WCHAR dllName[MAX_PATH];
    wcscpy_s(dllName, PathFindFileNameW(dllPath));

    // Ask for preset name
    WCHAR presetName[MAX_PRESET_NAME];
    swprintf_s(presetName, L"%s + %s", processName, dllName);

    InjectorPreset preset;
    preset.name = presetName;
    preset.processName = processName;
    preset.dllName = dllName;

    presets.push_back(preset);
    // If no default has been set yet, make the first saved preset the default
    if (gDefaultPresetName.empty())
    {
        gDefaultPresetName = preset.name;
    }
    SavePresetsToFile();

    // Update preset list
    UpdatePresetListBox();

    MessageBoxW(NULL, L"Preset saved successfully!", L"Success", MB_OK | MB_ICONINFORMATION);
}

// Load preset
void LoadPreset()
{
    int selIndex = (int)SendMessage(hPresetList, LB_GETCURSEL, 0, 0);
    if (selIndex == LB_ERR)
    {
        MessageBoxW(NULL, L"Please select a preset first.", L"Error", MB_OK | MB_ICONERROR);
        return;
    }

    if (selIndex >= (int)presets.size())
        return;

    const InjectorPreset& preset = presets[selIndex];

    // Set DLL path
    SetWindowTextW(hDllPath, preset.dllName.c_str());

    // Try to find and select the process in the list
    int count = (int)SendMessage(hProcessList, LB_GETCOUNT, 0, 0);
    for (int i = 0; i < count; i++)
    {
        WCHAR processText[512];
        SendMessageW(hProcessList, LB_GETTEXT, i, (LPARAM)processText);

        // Check if this process matches
        if (wcsstr(processText, preset.processName.c_str()) == processText)
        {
            SendMessage(hProcessList, LB_SETCURSEL, i, 0);
            MessageBoxW(NULL, L"Preset loaded! Click 'Inject DLL' to inject.", 
                L"Success", MB_OK | MB_ICONINFORMATION);
            return;
        }
    }

    MessageBoxW(NULL, L"Preset loaded, but target process is not currently running.", 
        L"Warning", MB_OK | MB_ICONWARNING);
}

// Delete preset
void DeletePreset()
{
    int selIndex = (int)SendMessage(hPresetList, LB_GETCURSEL, 0, 0);
    if (selIndex == LB_ERR)
    {
        MessageBoxW(NULL, L"Please select a preset to delete.", L"Error", MB_OK | MB_ICONERROR);
        return;
    }

    if (selIndex >= (int)presets.size())
        return;

    std::wstring removedName = presets[selIndex].name;

    presets.erase(presets.begin() + selIndex);
    // If we deleted the default, clear default or move to first one if available
    if (_wcsicmp(gDefaultPresetName.c_str(), removedName.c_str()) == 0)
    {
        if (!presets.empty())
            gDefaultPresetName = presets.front().name;
        else
            gDefaultPresetName.clear();
    }

    SavePresetsToFile();

    UpdatePresetListBox();

    MessageBoxW(NULL, L"Preset deleted successfully!", L"Success", MB_OK | MB_ICONINFORMATION);
}

// Helper: get config path
static bool TryGetConfigPath(WCHAR* configPath, DWORD cchConfigPath)
{
    if (!configPath || cchConfigPath == 0) return false;
    GetModuleFileNameW(NULL, configPath, cchConfigPath);
    PathRemoveFileSpecW(configPath);
    PathAppendW(configPath, CONFIG_FILE);
    return true;
}

// Load presets from file
void LoadPresetsFromFile()
{
    presets.clear();
    SendMessage(hPresetList, LB_RESETCONTENT, 0, 0);
    gDefaultPresetName.clear();

    WCHAR configPath[MAX_PATH];
    if (!TryGetConfigPath(configPath, MAX_PATH))
        return;

    // Check if config file exists
    if (!PathFileExistsW(configPath))
        return;

    // First load settings
    WCHAR defaultName[MAX_PRESET_NAME] = { 0 };
    GetPrivateProfileStringW(L"Settings", L"DefaultPreset", L"", defaultName, MAX_PRESET_NAME, configPath);
    if (wcslen(defaultName) > 0)
        gDefaultPresetName = defaultName;

    int autoInject = GetPrivateProfileIntW(L"Settings", L"AutoInject", 0, configPath);
    SendMessage(hAutoInjectCheck, BM_SETCHECK, autoInject ? BST_CHECKED : BST_UNCHECKED, 0);

    // Read config file sections for presets
    WCHAR sectionNames[4096] = { 0 };
    GetPrivateProfileSectionNamesW(sectionNames, 4096, configPath);

    WCHAR* section = sectionNames;
    while (*section)
    {
        // Skip the Settings section
        if (_wcsicmp(section, L"Settings") == 0)
        {
            section += wcslen(section) + 1;
            continue;
        }

        InjectorPreset preset;
        preset.name = section;

        WCHAR value[MAX_PATH];
        GetPrivateProfileStringW(section, L"ProcessName", L"", value, MAX_PATH, configPath);
        preset.processName = value;

        GetPrivateProfileStringW(section, L"DllName", L"", value, MAX_PATH, configPath);
        preset.dllName = value;

        if (!preset.processName.empty() && !preset.dllName.empty())
        {
            presets.push_back(preset);
        }

        section += wcslen(section) + 1;
    }

    UpdatePresetListBox();
}

// Save presets to file
void SavePresetsToFile()
{
    WCHAR configPath[MAX_PATH];
    if (!TryGetConfigPath(configPath, MAX_PATH))
        return;

    // Delete existing file
    DeleteFileW(configPath);

    // Write all presets
    for (const auto& preset : presets)
    {
        WritePrivateProfileStringW(preset.name.c_str(), L"ProcessName", 
            preset.processName.c_str(), configPath);
        WritePrivateProfileStringW(preset.name.c_str(), L"DllName", 
            preset.dllName.c_str(), configPath);
    }

    // Persist settings (default preset + auto-inject)
    WritePrivateProfileStringW(L"Settings", L"DefaultPreset", 
        gDefaultPresetName.empty() ? L"" : gDefaultPresetName.c_str(), configPath);

    BOOL autoInject = GetAutoInjectState();
    WritePrivateProfileStringW(L"Settings", L"AutoInject", autoInject ? L"1" : L"0", configPath);
}

// Auto-inject on startup
void AutoInjectOnStartup()
{
    // Check if auto-inject is enabled (state loaded from config in LoadPresetsFromFile)
    BOOL autoInject = GetAutoInjectState();
    
    // For initial startup, check if there are any presets
    if (presets.empty())
        return;

    // If there's only one preset or auto-inject is checked, try to inject
    if (autoInject && presets.size() > 0)
    {
        // Prefer default preset if set, otherwise first
        const InjectorPreset* pPreset = nullptr;
        if (!gDefaultPresetName.empty())
        {
            pPreset = FindPresetByName(gDefaultPresetName);
        }
        if (!pPreset)
        {
            pPreset = &presets[0];
        }

        const InjectorPreset& preset = *pPreset;
        
        // Try to find the process
        DWORD processId = GetProcessIdByName(preset.processName.c_str());
        if (processId != 0)
        {
            // Get full DLL path
            WCHAR exePath[MAX_PATH];
            GetModuleFileNameW(NULL, exePath, MAX_PATH);
            PathRemoveFileSpecW(exePath);
            
            WCHAR fullDllPath[MAX_PATH];
            PathCombineW(fullDllPath, exePath, preset.dllName.c_str());

            // Check if DLL exists and inject
            if (PathFileExistsW(fullDllPath))
            {
                if (InjectDllIntoProcess(processId, fullDllPath))
                {
                    WCHAR msg[512];
                    swprintf_s(msg, L"Auto-injected %s into %s on startup!", 
                        preset.dllName.c_str(), preset.processName.c_str());
                    MessageBoxW(NULL, msg, L"Auto-Inject Success", MB_OK | MB_ICONINFORMATION);
                }
            }
        }
    }
}

// Helpers for default preset handling and UI update
static const InjectorPreset* FindPresetByName(const std::wstring& name)
{
    for (const auto& preset : presets)
    {
        if (_wcsicmp(preset.name.c_str(), name.c_str()) == 0)
        {
            return &preset;
        }
    }
    return nullptr;
}

static void UpdatePresetListBox()
{
    SendMessage(hPresetList, LB_RESETCONTENT, 0, 0);

    for (const auto& preset : presets)
    {
        std::wstring display = preset.name;
        if (!gDefaultPresetName.empty() && FindPresetByName(gDefaultPresetName) == &preset)
        {
            display += L"  (default)";
        }
        SendMessageW(hPresetList, LB_ADDSTRING, 0, (LPARAM)display.c_str());
    }
}

static void SetDefaultPresetByIndex(int index)
{
    if (index < 0 || index >= (int)presets.size()) return;
    gDefaultPresetName = presets[index].name;
    UpdatePresetListBox();
}
