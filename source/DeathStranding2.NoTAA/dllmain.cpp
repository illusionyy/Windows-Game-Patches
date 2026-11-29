#include "stdafx.h"
#include "helper.hpp"
#include "memory.hpp"

HMODULE baseModule = GetModuleHandle(NULL);

#define wstr(s) L#s
#define wxstr(s) wstr(s)
#define _PROJECT_LOG_PATH _PROJECT_NAME L".log"

wchar_t exePath[_MAX_PATH] = { 0 };

// INI Variables
uint32_t uForceAAMode;

void ReadConfig(void)
{
    inipp::Ini<wchar_t> ini;
    // Get game name and exe path
    LOG(_PROJECT_NAME " Built: " __TIME__ " @ " __DATE__ "\n");
    LOG(L"Game Name: %s\n", Memory::GetVersionProductName().c_str());
    LOG(L"Game Path: %s\n", exePath);

    // Initialize config
    // UE4 games use launchers so config path is relative to launcher
    std::wstring config_path = _PROJECT_NAME L".ini";
    std::wifstream iniFile(config_path);
    if (!iniFile)
    {
        // no ini, lets generate one.
        LOG(L"Failed to load config file.\n");
        std::wstring ini_defaults = L"[Settings]\n"
                                    wstr(uForceAAMode)" = 0\n"
                                    "; Valid AA setting:\n"
                                    "; None     = 0\n"
                                    "; SMAA     = 1\n"
                                    "; TAA      = 2\n"
                                    "; PICO     = 3\n";
        std::wofstream iniFile(config_path);
        iniFile << ini_defaults;
        uForceAAMode = 0;
        LOG(L"Created default config file.\n");
    }
    else
    {
        ini.parse(iniFile);
        inipp::get_value(ini.sections[L"Settings"], wstr(uForceAAMode), uForceAAMode);
    }

    // Log config parse
    LOG(L"%s: %u\n", wstr(uForceAAMode), uForceAAMode);
}

void ForceAAMode(void)
{
    // 00007FF767A91AA7 | 83F8 06            | cmp eax, 6                                          --> B0 00 | mov al, 0
    //                                                                                                 90    | nop
    // 00007FF767A91AAA | 77 29              | ja ds2.7FF767A91AD5 
    // 00007FF767A91AAC | 41:8B8C85 FC1E6700 | mov ecx, dword ptr ds : [r13 + rax * 4 + 671EFC] 
    // 00007FF767A91AB4 | 49 : 03CD          | add rcx, r13 
    // 00007FF767A91AB7 | FFE1               | jmp rcx

    unsigned char mov_al_AA_nop[] = { 0xB0, 0x00, 0x90 };
    unsigned char edi_AA = 0;
    switch (uForceAAMode)
    {
        case 0:
            edi_AA = 0;
            LOG(L"Setting AA='None'.\n");
            break;
        case 1:
            edi_AA = 1;
            LOG(L"Setting AA='SMAA'.\n");
            break;
        case 2:
            edi_AA = 2;
            LOG(L"Setting AA='TAA'.\n");
            break;
        case 3:
            edi_AA = 3;
            LOG(L"Setting AA='PICO'.\n");
            break;
        // 4, 5, 6 are also compatible values, but are reserved for DLSS, FSR and XeSS
        // indicating that a third-party upscaler is in use
        default:
            LOG(L"Incompatible AA setting, defaulting to 'None'. Check ini file for valid AA values.\n");
    }
    mov_al_AA_nop[1] = edi_AA;
    WritePatchPattern(L"83 F8 06 77 29 41 8B ?? ?? ?? ?? ?? ??", mov_al_AA_nop, sizeof(mov_al_AA_nop), L"Force AA setting", 0);
}

DWORD __stdcall Main(void*)
{
    bLoggingEnabled = false;

    wchar_t LogPath[_MAX_PATH] = { 0 };
    wcscpy_s(exePath, _countof(exePath), GetRunningPath(exePath));
    _snwprintf_s(LogPath, _countof(LogPath), _TRUNCATE, L"%s\\%s", exePath, L"" _PROJECT_LOG_PATH);
    LoggingInit(L"" _PROJECT_NAME, LogPath);
    ReadConfig();

    ForceAAMode();

    LOG(L"Shutting down " wstr(fp_log) " file handle.\n");
    fclose(fp_log);
    return true;
}

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    {
        CreateThread(NULL, 0, Main, 0, NULL, 0);
    }
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}
