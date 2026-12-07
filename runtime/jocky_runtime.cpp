#include "jocky_runtime.h"
#include <windows.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>
#include <iomanip>

#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "advapi32.lib")

namespace {
    struct Finding {
        std::string category;
        std::string detail;
    };
    std::vector<Finding> g_findings;

    void recordFinding(const std::string& cat, const std::string& detail) {
        g_findings.push_back({cat, detail});
    }
}

int jocky_scan_processes() {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) {
        std::cerr << "[ERROR] Failed to take process snapshot.\n";
        return -1;
    }

    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);

    int count = 0;
    std::vector<std::string> sampleNames;

    if (Process32First(hSnap, &pe32)) {
        do {
            count++;
            if (sampleNames.size() < 5) {
                sampleNames.emplace_back(pe32.szExeFile);
            }
        } while (Process32Next(hSnap, &pe32));
    }
    CloseHandle(hSnap);

    std::ostringstream oss;
    oss << "Detected " << count << " running processes (Sample: ";
    for (size_t i = 0; i < sampleNames.size(); ++i) {
        oss << sampleNames[i] << (i + 1 < sampleNames.size() ? ", " : "");
    }
    oss << ")";

    std::cout << "[FORENSIC] " << oss.str() << "\n";
    recordFinding("PROCESS_SCAN", oss.str());
    return count;
}

std::string jocky_check_file_hashes(const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        std::string err = "File not found: " + filePath;
        std::cout << "[FORENSIC] " << err << "\n";
        recordFinding("FILE_HASH", err);
        return "ERROR_FILE_NOT_FOUND";
    }

    BCRYPT_ALG_HANDLE hAlg = nullptr;
    BCRYPT_HASH_HANDLE hHash = nullptr;
    DWORD cbHashObject = 0, cbData = 0, cbHash = 0;

    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) {
        return "ERROR_BCRYPT_INIT";
    }
    BCryptGetProperty(hAlg, BCRYPT_OBJECT_LENGTH, (PBYTE)&cbHashObject, sizeof(DWORD), &cbData, 0);
    BCryptGetProperty(hAlg, BCRYPT_HASH_LENGTH, (PBYTE)&cbHash, sizeof(DWORD), &cbData, 0);

    std::vector<BYTE> hashObject(cbHashObject);
    std::vector<BYTE> hash(cbHash);

    if (BCryptCreateHash(hAlg, &hHash, hashObject.data(), cbHashObject, nullptr, 0, 0) != 0) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return "ERROR_HASH_CREATE";
    }

    char buffer[4096];
    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
        BCryptHashData(hHash, reinterpret_cast<PBYTE>(buffer), static_cast<ULONG>(file.gcount()), 0);
    }

    BCryptFinishHash(hHash, hash.data(), cbHash, 0);
    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);

    std::ostringstream hexStream;
    hexStream << std::hex << std::setfill('0');
    for (BYTE b : hash) {
        hexStream << std::setw(2) << static_cast<int>(b);
    }

    std::string digest = hexStream.str();
    std::string msg = filePath + " -> SHA-256: " + digest;
    std::cout << "[FORENSIC] " << msg << "\n";
    recordFinding("FILE_HASH", msg);
    return digest;
}

void jocky_inspect_system_logs() {
    HANDLE hEventLog = OpenEventLogA(nullptr, "System");
    if (!hEventLog) {
        std::string err = "Unable to open Windows System Event Log (try running as Admin).";
        std::cout << "[FORENSIC] " << err << "\n";
        recordFinding("SYSTEM_LOGS", err);
        return;
    }

    DWORD totalRecords = 0;
    GetNumberOfEventLogRecords(hEventLog, &totalRecords);

    BYTE buffer[8192];
    DWORD bytesRead = 0, minBytesNeeded = 0;
    int sampled = 0;

    if (ReadEventLogA(hEventLog,
                      EVENTLOG_SEQUENTIAL_READ | EVENTLOG_BACKWARDS_READ,
                      0, buffer, sizeof(buffer), &bytesRead, &minBytesNeeded)) {
        BYTE* ptr = buffer;
        while (ptr < buffer + bytesRead && sampled < 5) {
            auto* rec = reinterpret_cast<EVENTLOGRECORD*>(ptr);
            sampled++;
            ptr += rec->Length;
        }
    }
    CloseEventLog(hEventLog);

    std::ostringstream oss;
    oss << "System Event Log inspected: " << totalRecords << " total records (sampled latest " << sampled << " events).";
    std::cout << "[FORENSIC] " << oss.str() << "\n";
    recordFinding("SYSTEM_LOGS", oss.str());
}

void jocky_check_startup() {
    HKEY hKey;
    const char* subKey = "Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    if (RegOpenKeyExA(HKEY_CURRENT_USER, subKey, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        recordFinding("STARTUP_CHECK", "Could not open HKCU Run registry key.");
        return;
    }

    char valueName[256];
    BYTE data[1024];
    DWORD index = 0, nameLen = sizeof(valueName), dataLen = sizeof(data), type = 0;
    int entryCount = 0;

    while (RegEnumValueA(hKey, index++, valueName, &nameLen, nullptr, &type, data, &dataLen) == ERROR_SUCCESS) {
        entryCount++;
        nameLen = sizeof(valueName);
        dataLen = sizeof(data);
    }
    RegCloseKey(hKey);

    std::ostringstream oss;
    oss << "Checked HKCU Startup Registry: found " << entryCount << " startup entries.";
    std::cout << "[FORENSIC] " << oss.str() << "\n";
    recordFinding("STARTUP_CHECK", oss.str());
}

void jocky_generate_alert(const std::string& message) {
    std::cout << "\n[!!! ALERT !!!] " << message << "\n\n";
    recordFinding("ALERT", message);
}

void jocky_generate_report() {
    std::cout << "\n========================================\n";
    std::cout << "     JOCKY FORENSIC ANALYSIS REPORT     \n";
    std::cout << "========================================\n";
    for (size_t i = 0; i < g_findings.size(); ++i) {
        std::cout << (i + 1) << ". [" << g_findings[i].category << "] "
                  << g_findings[i].detail << "\n";
    }
    std::cout << "========================================\n";
}