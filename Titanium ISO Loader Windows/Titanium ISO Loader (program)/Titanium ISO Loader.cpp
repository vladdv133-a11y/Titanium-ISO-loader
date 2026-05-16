#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <string>
#include <vector>
#include <fstream>
#include <filesystem>
#include <commctrl.h>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")

namespace fs = std::filesystem;

HWND hComboBox;
HBRUSH hBackBrush;

// Кольори macOS Tahoe
const COLORREF COL_BACK = RGB(25, 25, 25);
const COLORREF COL_TEXT = RGB(255, 255, 255);
const COLORREF COL_BLUE = RGB(0, 122, 255);

// --- ЛОГІКА ПІДГОТОВКИ ФЛЕШКИ ---

void prepareDisk(std::wstring drivePath) {
    wchar_t letter = drivePath[0];
    if (letter == L'C' || letter == L'c') return;
    
    // Сценарій для Diskpart: очистка, створення розділу та FAT32 з міткою TITANIUM
    std::wofstream script(L"dp.txt");
    script << L"select volume " << letter << L"\nclean\ncreate partition primary\n"
           << L"format fs=fat32 quick label=TITANIUM\nactive\nassign\n";
    script.close();
    
    std::system("diskpart /s dp.txt");
    _wremove(L"dp.txt");
}

void createAdvancedGrub(std::wstring drivePath) {
    try {
        std::wstring grubDir = drivePath + L"boot/grub/";
        std::wstring efiDir = drivePath + L"EFI/BOOT/";
        std::wstring isoDir = drivePath + L"iso/";
        
        fs::create_directories(grubDir + L"i386-pc/");
        fs::create_directories(efiDir);
        fs::create_directories(isoDir);

        // Генерація фінального конфігу для мультизавантаження
        std::ofstream cfg((grubDir + L"grub.cfg").c_str());
        cfg << "set timeout=15\n"
            << "set default=0\n\n"
            << "insmod part_gpt\n"
            << "insmod part_msdos\n"
            << "insmod fat\n"
            << "insmod ntfs\n"
            << "insmod loopback\n"
            << "insmod chain\n\n"
            
            << "# 1. Твоя GameOS (через ISO файл)\n"
            << "menuentry \"GameOS (Titanium Edition)\" {\n"
            << "    set isofile=\"/iso/gameos.iso\"\n"
            << "    loopback loop $isofile\n"
            << "    linux (loop)/casper/vmlinuz boot=casper iso-scan/filename=$isofile quiet splash\n"
            << "    initrd (loop)/casper/initrd.lz\n"
            << "}\n\n"
            
            << "# 2. Універсальний завантажувач Windows\n"
            << "menuentry \"Windows 11 Installer / Boot Existing\" {\n"
            << "    insmod chain\n"
            << "    search --no-floppy --set=root --file /EFI/Microsoft/Boot/bootmgfw.efi\n"
            << "    chainloader /EFI/Microsoft/Boot/bootmgfw.efi\n"
            << "}\n\n"
            
            << "# 3. Утиліти\n"
            << "menuentry \"Reboot System\" {\n"
            << "    reboot\n"
            << "}\n"
            << "menuentry \"Halt (Power Off)\" {\n"
            << "    halt\n"
            << "}\n";
        cfg.close();
    } catch (...) {}
}

void RefreshDrives() {
    SendMessage(hComboBox, CB_RESETCONTENT, 0, 0);
    for (wchar_t L = L'A'; L <= L'Z'; L++) {
        std::wstring path = std::wstring(1, L) + L":\\";
        if (GetDriveTypeW(path.c_str()) == DRIVE_REMOVABLE) {
            SendMessage(hComboBox, CB_ADDSTRING, 0, (LPARAM)path.c_str());
        }
    }
    if (SendMessage(hComboBox, CB_GETCOUNT, 0, 0) == 0) {
        SendMessage(hComboBox, CB_ADDSTRING, 0, (LPARAM)L"No USB Drives Found");
    }
    SendMessage(hComboBox, CB_SETCURSEL, 0, 0);
}

// --- ІНТЕРФЕЙС ---

LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            hBackBrush = CreateSolidBrush(COL_BACK);
            CreateWindowW(L"STATIC", L"Titanium Patcher v4.0", WS_VISIBLE | WS_CHILD | SS_CENTER, 0, 20, 500, 30, hWnd, NULL, NULL, NULL);
            hComboBox = CreateWindowW(L"COMBOBOX", NULL, CBS_DROPDOWNLIST | WS_CHILD | WS_VISIBLE | WS_VSCROLL, 50, 70, 400, 200, hWnd, NULL, NULL, NULL);
            CreateWindowW(L"BUTTON", L"Start Patching Loader", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 50, 120, 400, 50, hWnd, (HMENU)1, NULL, NULL);
            RefreshDrives();
            break;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORDLG: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, COL_TEXT);
            SetBkColor(hdc, COL_BACK);
            return (LRESULT)hBackBrush;
        }
        case WM_COMMAND: {
            if (LOWORD(wParam) == 1) {
                wchar_t selected[10];
                GetWindowTextW(hComboBox, selected, 10);
                std::wstring drive(selected);

                if (drive.find(L":\\") != std::wstring::npos) {
                    if (MessageBoxW(hWnd, L"Увага! Флешка буде повністю очищена.\nСтворити Titanium Multiboot Loader?", L"Confirm", MB_YESNO | MB_ICONWARNING) == IDYES) {
                        prepareDisk(drive);
                        createAdvancedGrub(drive);
                        MessageBoxW(hWnd, L"Успіх! Флешка готова.\n\n1. Поклади gameos.iso в /iso/\n2. Поклади bootx64.efi в /EFI/BOOT/\n3. Тепер вона вантажить ВСЕ!", L"Titanium v4.0", MB_OK | MB_ICONINFORMATION);
                    }
                }
            }
            break;
        }
        case WM_DESTROY:
            DeleteObject(hBackBrush);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hWnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"TitaniumV4";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassW(&wc);
    HWND hWnd = CreateWindowExW(0, L"TitaniumV4", L"Titanium Multiboot Patcher", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT, 515, 230, NULL, NULL, hInst, NULL);
    ShowWindow(hWnd, nCmdShow);
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}