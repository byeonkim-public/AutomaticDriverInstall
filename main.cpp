#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <fstream>
#include <filesystem>
#include <tlhelp32.h>

namespace fs = std::filesystem;

// Global variables
HWND g_hWnd = NULL;
std::wstring g_folderPath;
const wchar_t* CONFIG_FILE = L"folder_path.txt";

// Function declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void SaveFolderPath(const std::wstring& path);
std::wstring FindAMDCleanupUtility(const std::wstring& folderPath);
bool RunAMDCleanupUtility(const std::wstring& exePath);
HWND FindWindowByTitle(const wchar_t* title, int maxWaitSeconds = 10);
bool ClickButton(HWND hwnd, const wchar_t* buttonText);

// Window procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        // Enable drag and drop
        DragAcceptFiles(hwnd, TRUE);
        break;
    }

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        
        // Set background color
        RECT rect;
        GetClientRect(hwnd, &rect);
        HBRUSH hBrush = CreateSolidBrush(RGB(240, 240, 240));
        FillRect(hdc, &rect, hBrush);
        DeleteObject(hBrush);
        
        // Draw text
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(0, 0, 0));
        
        HFONT hFont = CreateFont(24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
        HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
        
        const wchar_t* text = L"Drag driver folder here";
        DrawText(hdc, text, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        
        SelectObject(hdc, hOldFont);
        DeleteObject(hFont);
        
        EndPaint(hwnd, &ps);
        break;
    }

    case WM_DROPFILES:
    {
        HDROP hDrop = (HDROP)wParam;
        wchar_t szFile[MAX_PATH];
        
        // Get the dropped file/folder path
        if (DragQueryFile(hDrop, 0, szFile, MAX_PATH))
        {
            // Check if it's a directory
            DWORD attrs = GetFileAttributes(szFile);
            if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY))
            {
                g_folderPath = szFile;
                
                // Save the folder path
                SaveFolderPath(g_folderPath);
                
                // Search for AMDCleanupUtility.exe
                std::wstring exePath = FindAMDCleanupUtility(g_folderPath);
                
                if (!exePath.empty())
                {
                    // Run the utility silently
                    RunAMDCleanupUtility(exePath);
                }
            }
        }
        
        DragFinish(hDrop);
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// Save folder path to text file
void SaveFolderPath(const std::wstring& path)
{
    std::wofstream file(CONFIG_FILE);
    if (file.is_open())
    {
        file << path;
        file.close();
    }
}

// Find AMDCleanupUtility.exe in the folder
std::wstring FindAMDCleanupUtility(const std::wstring& folderPath)
{
    try
    {
        for (const auto& entry : fs::recursive_directory_iterator(folderPath))
        {
            if (entry.is_regular_file())
            {
                std::wstring filename = entry.path().filename().wstring();
                // Case-insensitive comparison
                std::wstring filenameLower = filename;
                std::transform(filenameLower.begin(), filenameLower.end(), filenameLower.begin(), ::towlower);
                
                if (filenameLower == L"amdcleanuputility.exe")
                {
                    return entry.path().wstring();
                }
            }
        }
    }
    catch (const std::exception&)
    {
        // Handle any filesystem errors
    }
    
    return L"";
}

// Find window by title
HWND FindWindowByTitle(const wchar_t* title, int maxWaitSeconds)
{
    HWND hwnd = NULL;
    int attempts = maxWaitSeconds * 10; // Check every 100ms
    
    for (int i = 0; i < attempts; i++)
    {
        hwnd = FindWindow(NULL, title);
        if (hwnd != NULL)
            return hwnd;
        
        Sleep(100);
    }
    
    return NULL;
}

// Click a button in a window
bool ClickButton(HWND hwnd, const wchar_t* buttonText)
{
    if (hwnd == NULL)
        return false;
    
    // Find the button by text
    HWND hButton = FindWindowEx(hwnd, NULL, L"Button", buttonText);
    
    if (hButton == NULL)
    {
        // Try to find by partial match or enumerate all buttons
        HWND hChild = NULL;
        while ((hChild = FindWindowEx(hwnd, hChild, L"Button", NULL)) != NULL)
        {
            wchar_t buttonTextBuf[256];
            GetWindowText(hChild, buttonTextBuf, 256);
            
            // Case-insensitive comparison
            std::wstring btnText = buttonTextBuf;
            std::wstring searchText = buttonText;
            std::transform(btnText.begin(), btnText.end(), btnText.begin(), ::towlower);
            std::transform(searchText.begin(), searchText.end(), searchText.begin(), ::towlower);
            
            if (btnText.find(searchText) != std::wstring::npos)
            {
                hButton = hChild;
                break;
            }
        }
    }
    
    if (hButton != NULL)
    {
        // Send click message
        SendMessage(hButton, BM_CLICK, 0, 0);
        return true;
    }
    
    return false;
}

// Run AMDCleanupUtility and handle popups
bool RunAMDCleanupUtility(const std::wstring& exePath)
{
    // Launch with elevated privileges using ShellExecute
    SHELLEXECUTEINFO sei = { sizeof(sei) };
    sei.lpVerb = L"runas";  // Request elevation
    sei.lpFile = exePath.c_str();
    sei.nShow = SW_SHOWNORMAL;
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    
    if (!ShellExecuteEx(&sei))
    {
        return false;
    }
    
    // Wait a bit for the process to start
    Sleep(2000);
    
    // Handle first popup - click "No"
    HWND hFirstPopup = NULL;
    
    // Try to find the first popup window (may have various titles)
    for (int i = 0; i < 50; i++) // Wait up to 5 seconds
    {
        // Try common AMD Cleanup Utility window titles
        hFirstPopup = FindWindow(NULL, L"AMD Cleanup Utility");
        if (hFirstPopup == NULL)
            hFirstPopup = FindWindow(L"#32770", NULL); // Dialog class
        
        if (hFirstPopup != NULL)
            break;
        
        Sleep(100);
        hFirstPopup = NULL;
    }
    
    if (hFirstPopup != NULL)
    {
        Sleep(1000); // Wait for window to fully render
        
        // Bring window to foreground and activate it
        SetForegroundWindow(hFirstPopup);
        SetActiveWindow(hFirstPopup);
        BringWindowToTop(hFirstPopup);
        Sleep(500);
        
        // Simply press Enter - if No is the default button, this will select it
        PostMessage(hFirstPopup, WM_KEYDOWN, VK_RETURN, 0);
        PostMessage(hFirstPopup, WM_KEYUP, VK_RETURN, 0);
        
        Sleep(1000);
    }
    
    // Handle second popup - click "OK"
    HWND hSecondPopup = NULL;
    
    for (int i = 0; i < 50; i++) // Wait up to 5 seconds
    {
        hSecondPopup = FindWindow(NULL, L"AMD Cleanup Utility");
        if (hSecondPopup == NULL)
            hSecondPopup = FindWindow(L"#32770", NULL);
        
        if (hSecondPopup != NULL && hSecondPopup != hFirstPopup)
            break;
        
        Sleep(100);
        hSecondPopup = NULL;
    }
    
    if (hSecondPopup != NULL)
    {
        Sleep(500);
        
        // Bring window to foreground
        SetForegroundWindow(hSecondPopup);
        Sleep(200);
        
        // Click OK button
        ClickButton(hSecondPopup, L"OK");
        ClickButton(hSecondPopup, L"&OK");
        ClickButton(hSecondPopup, L"Ok");
        
        Sleep(1000);
    }
    
    // After second popup, continuously press Enter globally and look for Finish button
    HWND hCleanupWindow = NULL;
    HWND hFinalPopup = NULL;
    bool finishButtonClicked = false;
    
    Sleep(1000);
    
    // Find the main AMD Cleanup Utility window (not a dialog)
    for (int i = 0; i < 50; i++)
    {
        HWND hWnd = FindWindow(NULL, L"AMD Cleanup Utility");
        if (hWnd != NULL && hWnd != hFirstPopup && hWnd != hSecondPopup)
        {
            wchar_t className[256];
            GetClassName(hWnd, className, 256);
            
            if (wcscmp(className, L"#32770") != 0)
            {
                hCleanupWindow = hWnd;
                break;
            }
        }
        Sleep(100);
    }
    
    // Look for Finish button and wait indefinitely for final popup
    while (true)
    {
        // Check if final popup has appeared
        HWND hDialog = FindWindow(L"#32770", NULL);
        if (hDialog != NULL && hDialog != hFirstPopup && hDialog != hSecondPopup)
        {
            // Check static text controls in the dialog
            HWND hStatic = FindWindowEx(hDialog, NULL, L"Static", NULL);
            if (hStatic != NULL)
            {
                wchar_t staticText[1024];
                GetWindowText(hStatic, staticText, 1024);
                
                std::wstring text = staticText;
                std::transform(text.begin(), text.end(), text.begin(), ::towlower);
                
                // Check if this is the reboot popup
                if (text.find(L"actions taken by amd cleanup utility require a system reboot") != std::wstring::npos)
                {
                    hFinalPopup = hDialog;
                    break;
                }
            }
        }
        
        // Look for Finish button in cleanup window
        if (hCleanupWindow != NULL && IsWindow(hCleanupWindow) && !finishButtonClicked)
        {
            HWND hFinishButton = NULL;
            HWND hChild = NULL;
            
            while ((hChild = FindWindowEx(hCleanupWindow, hChild, NULL, NULL)) != NULL)
            {
                wchar_t className[256];
                GetClassName(hChild, className, 256);
                
                if (wcscmp(className, L"Button") == 0)
                {
                    wchar_t buttonText[256];
                    GetWindowText(hChild, buttonText, 256);
                    
                    std::wstring btnText = buttonText;
                    std::transform(btnText.begin(), btnText.end(), btnText.begin(), ::towlower);
                    
                    if (btnText.find(L"finish") != std::wstring::npos)
                    {
                        hFinishButton = hChild;
                        break;
                    }
                }
            }
            
            if (hFinishButton != NULL)
            {
                SendMessage(hFinishButton, BM_CLICK, 0, 0);
                finishButtonClicked = true;
                Sleep(500);
            }
        }
        
        // Press Enter globally
        keybd_event(VK_RETURN, 0, 0, 0);
        Sleep(10);
        keybd_event(VK_RETURN, 0, KEYEVENTF_KEYUP, 0);
        
        Sleep(100);
    }
    
    if (hFinalPopup != NULL)
    {
        Sleep(500);
        
        // Bring window to foreground
        SetForegroundWindow(hFinalPopup);
        Sleep(200);
        
        // Click "Yes" button on final popup
        ClickButton(hFinalPopup, L"Yes");
        ClickButton(hFinalPopup, L"&Yes");
        ClickButton(hFinalPopup, L"Y");
    }
    
    // Close handle if we have one
    if (sei.hProcess)
    {
        CloseHandle(sei.hProcess);
    }
    
    return true;
}

// Main entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"AMDDriverFolderDropper";
    
    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    
    RegisterClass(&wc);
    
    // Create the window
    g_hWnd = CreateWindowEx(
        WS_EX_ACCEPTFILES,
        CLASS_NAME,
        L"AMD Driver Folder Dropper",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 500, 300,
        NULL,
        NULL,
        hInstance,
        NULL
    );
    
    if (g_hWnd == NULL)
    {
        return 0;
    }
    
    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);
    
    // Message loop
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return 0;
}
