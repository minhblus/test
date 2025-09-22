#pragma once
#include <Windows.h>
#include <TlHelp32.h>
#include <string>
#include <vector>
#include <codecvt>
#include <locale>

namespace memory
{
    inline NTSTATUS(NTAPI* syscall_NtReadVirtualMemory)(HANDLE, PVOID, PVOID, ULONG, PULONG) = nullptr;
    inline NTSTATUS(NTAPI* syscall_NtWriteVirtualMemory)(HANDLE, PVOID, PVOID, ULONG, PULONG) = nullptr;
    inline HANDLE handle = nullptr;
    inline DWORD pid = 0;

    // Attach vào process theo tên
    inline bool attach(const std::wstring& processName = L"RobloxPlayerBeta.exe")
    {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) return false;

        PROCESSENTRY32W entry;
        entry.dwSize = sizeof(entry);

        if (Process32FirstW(snapshot, &entry))
        {
            do {
                if (!_wcsicmp(entry.szExeFile, processName.c_str()))
                {
                    pid = entry.th32ProcessID;
                    handle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
                    CloseHandle(snapshot);
                    return handle != nullptr;
                }
            } while (Process32NextW(snapshot, &entry));
        }

        CloseHandle(snapshot);
        return false;
    }

    inline void detach()
    {
        if (handle)
            CloseHandle(handle);
        handle = nullptr;
        pid = 0;
    }

    // Đọc giá trị bất kỳ
    template<typename T>
    inline T read(uintptr_t addy)
    {
        static const auto NtReadVirtualMemory = reinterpret_cast<NTSTATUS(NTAPI*)(HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T)>(
            GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtReadVirtualMemory")
            );

        T buffer{};
        SIZE_T bytesRead{};
        NtReadVirtualMemory(handle, reinterpret_cast<PVOID>(addy), &buffer, sizeof(T), &bytesRead);
        return buffer;

    }

    inline NTSTATUS(NTAPI* NtWriteVirtualMemory)(HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T) = reinterpret_cast<decltype(NtWriteVirtualMemory)>(GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtWriteVirtualMemory"));

    __forceinline bool write_bytes(uint64_t address, const void* buffer, size_t size) {
        if (!NtWriteVirtualMemory || !handle) return false;
        SIZE_T bytesWritten{};
        NTSTATUS status = NtWriteVirtualMemory(handle, (PVOID)address, (PVOID)buffer, size, &bytesWritten);
        return status >= 0 && bytesWritten == size;
    }

    template <typename T>
    __forceinline bool write(uint64_t address, const T& buffer) {
        return write_bytes(address, &buffer, sizeof(T));
    }

    inline std::string wstring_to_utf8(const std::wstring& wstr) {
        if (wstr.empty()) return "";

        int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), nullptr, 0, nullptr, nullptr);
        std::string strTo(size_needed, 0);
        WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &strTo[0], size_needed, nullptr, nullptr);
        return strTo;
    }
    inline std::wstring read_wstring(uintptr_t address, size_t length)
    {
        std::vector<wchar_t> buffer(length);
        ReadProcessMemory(memory::handle, (LPCVOID)address, buffer.data(), length * sizeof(wchar_t), nullptr);
        return std::wstring(buffer.data(), length);
    }




    // Đọc char* (ANSI)
    std::string readString(uintptr_t address) {
        std::string result;
        char character;
        int offset = 0;

        int32_t StrLength = read<int32_t>(address + 0x18);

        if (StrLength >= 16) {
            address = read<uintptr_t>(address);
        }

        while ((character = read<char>(address + offset)) != 0)
        {
            result.push_back(character);
            offset += sizeof(character);
        }

        return result;
    }

    // Đọc 1 array raw
    inline bool read_array(uintptr_t address, void* buffer, size_t size)
    {
        if (!handle || !address || !buffer || size == 0) return false;
        SIZE_T bytesRead = 0;
        return ReadProcessMemory(handle, (LPCVOID)address, buffer, size, &bytesRead) && bytesRead == size;
    }

    // Đọc System.String (Roblox/Unity style)
    inline std::string read_dotnet_string(uintptr_t address)
    {
        int32_t StrLength = read<int32_t>(address + 0x18);
        uintptr_t strPtr = address;

        if (StrLength >= 16) {
            strPtr = read<uintptr_t>(address);
        }

        std::string result;
        for (int i = 0; i < StrLength; i++)
        {
            char c = read<char>(strPtr + i);
            if (c == 0) break;
            result.push_back(c);
        }
        return result;
    }

    // Lấy base module
    inline uintptr_t getModuleBase(const std::wstring& moduleName = L"RobloxPlayerBeta.exe")
    {
        if (!pid) return 0;
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (snapshot == INVALID_HANDLE_VALUE) return 0;

        MODULEENTRY32W modEntry;
        modEntry.dwSize = sizeof(modEntry);

        if (Module32FirstW(snapshot, &modEntry))
        {
            do {
                if (!_wcsicmp(modEntry.szModule, moduleName.c_str()))
                {
                    CloseHandle(snapshot);
                    return reinterpret_cast<uintptr_t>(modEntry.modBaseAddr);
                }
            } while (Module32NextW(snapshot, &modEntry));
        }

        CloseHandle(snapshot);
        return 0;
    }
} // namespace memory
