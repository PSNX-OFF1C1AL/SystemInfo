#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#ifdef _WIN32
#include <windows.h>
#include <comdef.h>
#include <Wbemidl.h>
#include <powerbase.h>
#pragma comment(lib, "wbemuuid.lib")
#pragma comment(lib, "powrprof.lib")
#endif

#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <sstream>
#include <limits>

struct RamInfo {
    uint64_t totalPhysical;
    uint64_t availablePhysical;
    uint64_t usedPhysical;
    int usagePercent;
};

struct CpuInfo {
    std::string name;
    int physicalCores;
    int logicalCores;
    std::string manufacturer;
    int maxClockSpeed;
    std::string socket;
};

struct GpuInfo {
    std::string name;
    std::string driverVersion;
};

struct DiskInfo {
    std::string drive;
    std::string label;
    std::string filesystem;
    uint64_t totalSize;
    uint64_t freeSize;
    uint64_t usedSize;
    int usagePercent;
};

struct BiosInfo {
    std::string manufacturer;
    std::string version;
    std::string releaseDate;
    std::string serialNumber;
};

struct MotherboardInfo {
    std::string manufacturer;
    std::string product;
    std::string version;
    std::string serialNumber;
};

struct OsInfo {
    std::string name;
    std::string version;
    std::string build;
    std::string architecture;
    std::string installDate;
};

void ClearScreen() {
    system("cls");
}

int GetChoice(int from, int to) {
    int choice;
    while (true) {
        std::cout << "> ";
        if (std::cin >> choice && choice >= from && choice <= to) {
            std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
            return choice;
        }
        std::cout << "Invalid! Enter " << from << "-" << to << "\n";
        std::cin.clear();
        std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    }
}

std::string FormatBytes(uint64_t bytes) {
    const char* units[] = { "B", "KB", "MB", "GB", "TB" };
    int unit = 0;
    double size = static_cast<double>(bytes);
    while (size >= 1024 && unit < 4) {
        size /= 1024;
        unit++;
    }
    std::stringstream ss;
    ss << std::fixed << std::setprecision(1) << size << " " << units[unit];
    return ss.str();
}

std::string GetWmiString(IWbemServices* pSvc, const std::wstring& className,
    const std::wstring& property) {
    std::string result = "N/A";

    std::wstring query = L"SELECT * FROM " + className;
    IEnumWbemClassObject* pEnumerator = nullptr;

    HRESULT hres = pSvc->ExecQuery(
        _bstr_t(L"WQL"),
        _bstr_t(query.c_str()),
        WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
        nullptr,
        &pEnumerator);

    if (SUCCEEDED(hres) && pEnumerator) {
        IWbemClassObject* pclsObj = nullptr;
        ULONG uReturn = 0;

        while (pEnumerator) {
            hres = pEnumerator->Next(WBEM_INFINITE, 1, &pclsObj, &uReturn);
            if (uReturn == 0) break;

            VARIANT vtProp;
            hres = pclsObj->Get(property.c_str(), 0, &vtProp, 0, 0);
            if (SUCCEEDED(hres) && vtProp.vt == VT_BSTR) {
                std::wstring ws(vtProp.bstrVal, SysStringLen(vtProp.bstrVal));
                result = std::string(ws.begin(), ws.end());
            }
            VariantClear(&vtProp);
            pclsObj->Release();
        }
        pEnumerator->Release();
    }

    return result;
}

CpuInfo GetCpuInfo(IWbemServices* pSvc) {
    CpuInfo info = {};

    std::wstring query = L"SELECT * FROM Win32_Processor";
    IEnumWbemClassObject* pEnumerator = nullptr;

    HRESULT hres = pSvc->ExecQuery(
        _bstr_t(L"WQL"),
        _bstr_t(query.c_str()),
        WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
        nullptr,
        &pEnumerator);

    if (SUCCEEDED(hres) && pEnumerator) {
        IWbemClassObject* pclsObj = nullptr;
        ULONG uReturn = 0;

        hres = pEnumerator->Next(WBEM_INFINITE, 1, &pclsObj, &uReturn);
        if (uReturn != 0) {
            VARIANT vtProp;

            hres = pclsObj->Get(L"Name", 0, &vtProp, 0, 0);
            if (SUCCEEDED(hres) && vtProp.vt == VT_BSTR) {
                std::wstring ws(vtProp.bstrVal, SysStringLen(vtProp.bstrVal));
                info.name = std::string(ws.begin(), ws.end());
            }
            VariantClear(&vtProp);

            hres = pclsObj->Get(L"Manufacturer", 0, &vtProp, 0, 0);
            if (SUCCEEDED(hres) && vtProp.vt == VT_BSTR) {
                std::wstring ws(vtProp.bstrVal, SysStringLen(vtProp.bstrVal));
                info.manufacturer = std::string(ws.begin(), ws.end());
            }
            VariantClear(&vtProp);

            hres = pclsObj->Get(L"NumberOfCores", 0, &vtProp, 0, 0);
            if (SUCCEEDED(hres)) info.physicalCores = vtProp.uintVal;
            VariantClear(&vtProp);

            hres = pclsObj->Get(L"NumberOfLogicalProcessors", 0, &vtProp, 0, 0);
            if (SUCCEEDED(hres)) info.logicalCores = vtProp.uintVal;
            VariantClear(&vtProp);

            hres = pclsObj->Get(L"MaxClockSpeed", 0, &vtProp, 0, 0);
            if (SUCCEEDED(hres)) info.maxClockSpeed = vtProp.uintVal;
            VariantClear(&vtProp);

            hres = pclsObj->Get(L"SocketDesignation", 0, &vtProp, 0, 0);
            if (SUCCEEDED(hres) && vtProp.vt == VT_BSTR) {
                std::wstring ws(vtProp.bstrVal, SysStringLen(vtProp.bstrVal));
                info.socket = std::string(ws.begin(), ws.end());
            }
            VariantClear(&vtProp);

            pclsObj->Release();
        }
        pEnumerator->Release();
    }

    return info;
}

std::vector<GpuInfo> GetGpuInfo(IWbemServices* pSvc) {
    std::vector<GpuInfo> gpus;

    std::wstring query = L"SELECT * FROM Win32_VideoController";
    IEnumWbemClassObject* pEnumerator = nullptr;

    HRESULT hres = pSvc->ExecQuery(
        _bstr_t(L"WQL"),
        _bstr_t(query.c_str()),
        WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
        nullptr,
        &pEnumerator);

    if (SUCCEEDED(hres) && pEnumerator) {
        IWbemClassObject* pclsObj = nullptr;
        ULONG uReturn = 0;

        while (pEnumerator) {
            hres = pEnumerator->Next(WBEM_INFINITE, 1, &pclsObj, &uReturn);
            if (uReturn == 0) break;

            GpuInfo info = {};
            VARIANT vtProp;

            hres = pclsObj->Get(L"Name", 0, &vtProp, 0, 0);
            if (SUCCEEDED(hres) && vtProp.vt == VT_BSTR) {
                std::wstring ws(vtProp.bstrVal, SysStringLen(vtProp.bstrVal));
                info.name = std::string(ws.begin(), ws.end());
            }
            VariantClear(&vtProp);

            hres = pclsObj->Get(L"PNPDeviceID", 0, &vtProp, 0, 0);
            std::string pnpId;
            if (SUCCEEDED(hres) && vtProp.vt == VT_BSTR) {
                std::wstring ws(vtProp.bstrVal, SysStringLen(vtProp.bstrVal));
                pnpId = std::string(ws.begin(), ws.end());
            }
            VariantClear(&vtProp);

            std::string venDev;
            size_t venPos = pnpId.find("VEN_");
            if (venPos != std::string::npos) {
                venDev = pnpId.substr(venPos, 21);
            }

            HKEY hKey;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}",
                0, KEY_ENUMERATE_SUB_KEYS, &hKey) == ERROR_SUCCESS) {

                char subKeyName[256];
                DWORD index = 0;

                while (RegEnumKeyA(hKey, index, subKeyName, sizeof(subKeyName)) == ERROR_SUCCESS) {
                    HKEY hSubKey;
                    if (RegOpenKeyExA(hKey, subKeyName, 0, KEY_READ, &hSubKey) == ERROR_SUCCESS) {
                        char matchId[256] = {};
                        DWORD size = sizeof(matchId);
                        RegQueryValueExA(hSubKey, "MatchingDeviceId", nullptr, nullptr,
                            (LPBYTE)matchId, &size);

                        if (!venDev.empty() && strstr(matchId, venDev.c_str())) {
                            RegCloseKey(hSubKey);
                            break;
                        }
                        RegCloseKey(hSubKey);
                    }
                    index++;
                }
                RegCloseKey(hKey);
            }

            hres = pclsObj->Get(L"DriverVersion", 0, &vtProp, 0, 0);
            if (SUCCEEDED(hres) && vtProp.vt == VT_BSTR) {
                std::wstring ws(vtProp.bstrVal, SysStringLen(vtProp.bstrVal));
                info.driverVersion = std::string(ws.begin(), ws.end());
            }
            VariantClear(&vtProp);

            gpus.push_back(info);
            pclsObj->Release();
        }
        pEnumerator->Release();
    }

    return gpus;
}

RamInfo GetRamInfo() {
    RamInfo info = {};
    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(memStatus);
    if (GlobalMemoryStatusEx(&memStatus)) {
        info.totalPhysical = memStatus.ullTotalPhys;
        info.availablePhysical = memStatus.ullAvailPhys;
        info.usedPhysical = info.totalPhysical - info.availablePhysical;
        info.usagePercent = (int)((double)info.usedPhysical / info.totalPhysical * 100);
    }
    return info;
}

std::vector<DiskInfo> GetDiskInfo() {
    std::vector<DiskInfo> disks;

    char drives[256];
    if (GetLogicalDriveStringsA(sizeof(drives), drives)) {
        for (char* drive = drives; *drive; drive += strlen(drive) + 1) {
            UINT driveType = GetDriveTypeA(drive);
            if (driveType != DRIVE_FIXED) continue;

            DiskInfo info;
            info.drive = drive;

            char volumeName[256];
            char fileSystem[256];

            if (GetVolumeInformationA(drive, volumeName, sizeof(volumeName),
                nullptr, nullptr, nullptr, fileSystem, sizeof(fileSystem))) {
                info.label = volumeName;
                info.filesystem = fileSystem;
            }
            else {
                info.label = "N/A";
                info.filesystem = "N/A";
            }

            ULARGE_INTEGER freeBytesAvailable, totalBytes, totalFreeBytes;
            if (GetDiskFreeSpaceExA(drive, &freeBytesAvailable, &totalBytes, &totalFreeBytes)) {
                info.totalSize = totalBytes.QuadPart;
                info.freeSize = freeBytesAvailable.QuadPart;
                info.usedSize = info.totalSize - info.freeSize;
                info.usagePercent = (int)((double)info.usedSize / info.totalSize * 100);
            }

            disks.push_back(info);
        }
    }

    return disks;
}

OsInfo GetOsInfo() {
    OsInfo info;

    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    if (ntdll) {
        typedef LONG(WINAPI* RtlGetVersionPtr)(PRTL_OSVERSIONINFOW);
        RtlGetVersionPtr RtlGetVersion = (RtlGetVersionPtr)GetProcAddress(ntdll, "RtlGetVersion");

        if (RtlGetVersion) {
            RTL_OSVERSIONINFOW osInfo = {};
            osInfo.dwOSVersionInfoSize = sizeof(osInfo);
            if (RtlGetVersion(&osInfo) == 0) {
                std::stringstream ss;
                ss << osInfo.dwMajorVersion << "." << osInfo.dwMinorVersion;
                info.version = ss.str();
                info.build = std::to_string(osInfo.dwBuildNumber);
            }
        }
    }

    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
        "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
        0, KEY_READ, &hKey) == ERROR_SUCCESS) {

        char productName[256];
        DWORD size = sizeof(productName);
        if (RegQueryValueExA(hKey, "ProductName", nullptr, nullptr,
            (LPBYTE)productName, &size) == ERROR_SUCCESS) {
            info.name = productName;
        }

        DWORD installTime;
        size = sizeof(installTime);
        if (RegQueryValueExA(hKey, "InstallDate", nullptr, nullptr,
            (LPBYTE)&installTime, &size) == ERROR_SUCCESS) {
            time_t installTimeT = installTime;
            char dateStr[64];
            struct tm timeinfo;
            localtime_s(&timeinfo, &installTimeT);
            strftime(dateStr, sizeof(dateStr), "%Y-%m-%d %H:%M:%S", &timeinfo);
            info.installDate = dateStr;
        }

        RegCloseKey(hKey);
    }

    SYSTEM_INFO sysInfo;
    GetNativeSystemInfo(&sysInfo);
    switch (sysInfo.wProcessorArchitecture) {
    case PROCESSOR_ARCHITECTURE_AMD64: info.architecture = "x64 (64-bit)"; break;
    case PROCESSOR_ARCHITECTURE_INTEL: info.architecture = "x86 (32-bit)"; break;
    case PROCESSOR_ARCHITECTURE_ARM64: info.architecture = "ARM64"; break;
    default: info.architecture = "Unknown";
    }

    return info;
}

std::string GetUptime() {
    uint64_t uptime = GetTickCount64() / 1000;
    int days = uptime / 86400;
    int hours = (uptime % 86400) / 3600;
    int minutes = (uptime % 3600) / 60;
    int seconds = uptime % 60;

    std::stringstream ss;
    if (days > 0) ss << days << "d ";
    ss << hours << "h " << minutes << "m " << seconds << "s";
    return ss.str();
}

std::string GetComputerNameStr() {
    char name[256];
    DWORD size = sizeof(name);
    if (GetComputerNameA(name, &size)) return std::string(name);
    return "Unknown";
}

std::string GetUserNameStr() {
    char name[256];
    DWORD size = sizeof(name);
    if (GetUserNameA(name, &size)) return std::string(name);
    return "Unknown";
}

void ShowBiosInfo() {
    HRESULT hres;

    hres = CoInitializeEx(0, COINIT_MULTITHREADED);
    if (FAILED(hres)) {
        std::cout << "WMI init failed\n";
        return;
    }

    IWbemLocator* pLoc = nullptr;
    IWbemServices* pSvc = nullptr;

    hres = CoCreateInstance(CLSID_WbemLocator, 0, CLSCTX_INPROC_SERVER,
        IID_IWbemLocator, (LPVOID*)&pLoc);

    hres = pLoc->ConnectServer(_bstr_t(L"ROOT\\CIMV2"), nullptr, nullptr, 0,
        NULL, 0, 0, &pSvc);

    CoSetProxyBlanket(pSvc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
        RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);

    ClearScreen();
    std::cout << "+--------------------------------------------------------------+\n";
    std::cout << "|                    SYSTEM INFO v2.0                         |\n";
    std::cout << "+--------------------------------------------------------------+\n";
    std::cout << "|                      BIOS INFO                              |\n";
    std::cout << "+--------------------------------------------------------------+\n";

    BiosInfo bios;
    bios.manufacturer = GetWmiString(pSvc, L"Win32_BIOS", L"Manufacturer");
    bios.version = GetWmiString(pSvc, L"Win32_BIOS", L"Version");
    bios.releaseDate = GetWmiString(pSvc, L"Win32_BIOS", L"ReleaseDate");
    bios.serialNumber = GetWmiString(pSvc, L"Win32_BIOS", L"SerialNumber");

    std::cout << "| Manufacturer: " << std::setw(50) << std::left << bios.manufacturer << "|\n";
    std::cout << "| Version:      " << std::setw(50) << std::left << bios.version << "|\n";
    std::cout << "| Release Date: " << std::setw(50) << std::left << bios.releaseDate << "|\n";
    std::cout << "| Serial:       " << std::setw(50) << std::left << bios.serialNumber << "|\n";
    std::cout << "+--------------------------------------------------------------+\n";

    std::cout << "|                   MOTHERBOARD INFO                           |\n";
    std::cout << "+--------------------------------------------------------------+\n";

    MotherboardInfo mb;
    mb.manufacturer = GetWmiString(pSvc, L"Win32_BaseBoard", L"Manufacturer");
    mb.product = GetWmiString(pSvc, L"Win32_BaseBoard", L"Product");
    mb.version = GetWmiString(pSvc, L"Win32_BaseBoard", L"Version");
    mb.serialNumber = GetWmiString(pSvc, L"Win32_BaseBoard", L"SerialNumber");

    std::cout << "| Manufacturer: " << std::setw(50) << std::left << mb.manufacturer << "|\n";
    std::cout << "| Product:      " << std::setw(50) << std::left << mb.product << "|\n";
    std::cout << "| Version:      " << std::setw(50) << std::left << mb.version << "|\n";
    std::cout << "| Serial:       " << std::setw(50) << std::left << mb.serialNumber << "|\n";
    std::cout << "+--------------------------------------------------------------+\n";

    pSvc->Release();
    pLoc->Release();
    CoUninitialize();
}

void ShowAllSystemInfo() {
    HRESULT hres;

    hres = CoInitializeEx(0, COINIT_MULTITHREADED);
    if (FAILED(hres)) {
        std::cout << "WMI init failed\n";
        return;
    }

    IWbemLocator* pLoc = nullptr;
    IWbemServices* pSvc = nullptr;

    hres = CoCreateInstance(CLSID_WbemLocator, 0, CLSCTX_INPROC_SERVER,
        IID_IWbemLocator, (LPVOID*)&pLoc);

    hres = pLoc->ConnectServer(_bstr_t(L"ROOT\\CIMV2"), nullptr, nullptr, 0,
        NULL, 0, 0, &pSvc);

    CoSetProxyBlanket(pSvc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
        RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);

    ClearScreen();

    std::cout << "+--------------------------------------------------------------+\n";
    std::cout << "|                    SYSTEM INFO v2.0                         |\n";
    std::cout << "+--------------------------------------------------------------+\n";

    OsInfo os = GetOsInfo();
    std::cout << "|                     OPERATING SYSTEM                         |\n";
    std::cout << "+--------------------------------------------------------------+\n";
    std::cout << "| OS:           " << std::setw(50) << std::left << os.name << "|\n";
    std::cout << "| Version:      " << std::setw(50) << std::left << os.version << "|\n";
    std::cout << "| Build:        " << std::setw(50) << std::left << os.build << "|\n";
    std::cout << "| Architecture: " << std::setw(50) << std::left << os.architecture << "|\n";
    std::cout << "| Computer:     " << std::setw(50) << std::left << GetComputerNameStr() << "|\n";
    std::cout << "| User:         " << std::setw(50) << std::left << GetUserNameStr() << "|\n";
    std::cout << "| Uptime:       " << std::setw(50) << std::left << GetUptime() << "|\n";
    if (!os.installDate.empty()) {
        std::cout << "| Installed:    " << std::setw(50) << std::left << os.installDate << "|\n";
    }
    std::cout << "+--------------------------------------------------------------+\n";

    CpuInfo cpu = GetCpuInfo(pSvc);
    std::cout << "|                        PROCESSOR                             |\n";
    std::cout << "+--------------------------------------------------------------+\n";
    std::cout << "| Name:         " << std::setw(50) << std::left << (cpu.name.length() > 50 ? cpu.name.substr(0, 47) + "..." : cpu.name) << "|\n";
    std::cout << "| Manufacturer: " << std::setw(50) << std::left << cpu.manufacturer << "|\n";
    std::cout << "| Cores:        " << cpu.physicalCores << " physical, " << cpu.logicalCores << " logical                        |\n";
    std::cout << "| Max Speed:    " << cpu.maxClockSpeed << " MHz" << std::string(40, ' ') << "|\n";
    std::cout << "| Socket:       " << std::setw(50) << std::left << cpu.socket << "|\n";
    std::cout << "+--------------------------------------------------------------+\n";

    RamInfo ram = GetRamInfo();
    std::cout << "|                         MEMORY                               |\n";
    std::cout << "+--------------------------------------------------------------+\n";
    std::cout << "| Total:        " << std::setw(50) << std::left << FormatBytes(ram.totalPhysical) << "|\n";
    std::cout << "| Used:         " << std::setw(50) << std::left << FormatBytes(ram.usedPhysical) << "|\n";
    std::cout << "| Available:    " << std::setw(50) << std::left << FormatBytes(ram.availablePhysical) << "|\n";
    std::cout << "| Usage:        [";
    int barWidth = 43;
    int filled = ram.usagePercent * barWidth / 100;
    for (int i = 0; i < barWidth; i++) std::cout << (i < filled ? "#" : ".");
    std::cout << "] " << ram.usagePercent << "%  |\n";
    std::cout << "+--------------------------------------------------------------+\n";

    auto gpus = GetGpuInfo(pSvc);
    std::cout << "|                      GRAPHICS                                |\n";
    std::cout << "+--------------------------------------------------------------+\n";
    for (size_t i = 0; i < gpus.size(); i++) {
        std::cout << "| GPU #" << (i + 1) << ":       " << std::setw(50) << std::left << (gpus[i].name.length() > 50 ? gpus[i].name.substr(0, 47) + "..." : gpus[i].name) << "|\n";
        std::cout << "| Driver:       " << std::setw(50) << std::left << gpus[i].driverVersion << "|\n";
        std::cout << "+--------------------------------------------------------------+\n";
    }

    auto disks = GetDiskInfo();
    std::cout << "|                      STORAGE                                 |\n";
    std::cout << "+--------------------------------------------------------------+\n";
    std::cout << "| Drive | Label      | FS    | Total      | Used       | Use% |\n";
    std::cout << "+-------+------------+-------+------------+------------+------+\n";
    for (const auto& disk : disks) {
        std::string label = disk.label;
        if (label.length() > 10) label = label.substr(0, 7) + "...";

        std::cout << "| " << std::setw(5) << std::left << disk.drive;
        std::cout << "| " << std::setw(10) << std::left << label;
        std::cout << "| " << std::setw(5) << std::left << disk.filesystem;
        std::cout << "| " << std::setw(10) << std::left << FormatBytes(disk.totalSize);
        std::cout << "| " << std::setw(10) << std::left << FormatBytes(disk.usedSize);
        std::cout << "| " << std::setw(4) << std::right << disk.usagePercent << "% |\n";
    }
    std::cout << "+-------+------------+-------+------------+------------+------+\n";

    pSvc->Release();
    pLoc->Release();
    CoUninitialize();
}

int main() {
    bool running = true;

    while (running) {
        ClearScreen();
        std::cout << "+--------------------------------------------------------------+\n";
        std::cout << "|                    SYSTEM INFO v2.0                         |\n";
        std::cout << "+--------------------------------------------------------------+\n";
        std::cout << "|                       MAIN MENU                             |\n";
        std::cout << "+--------------------------------------------------------------+\n";
        std::cout << "| 1 - Full system information                                  |\n";
        std::cout << "| 2 - BIOS & Motherboard info                                  |\n";
        std::cout << "| 3 - Exit                                                     |\n";
        std::cout << "+--------------------------------------------------------------+\n\n";

        int choice = GetChoice(1, 3);

        switch (choice) {
        case 1:
            ShowAllSystemInfo();
            std::cout << "\nPress Enter...";
            std::cin.get();
            break;

        case 2:
            ShowBiosInfo();
            std::cout << "\nPress Enter...";
            std::cin.get();
            break;

        case 3:
            running = false;
            std::cout << "Goodbye!\n";
            break;
        }
    }

    return 0;
}