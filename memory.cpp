#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <iostream>
#include <mmsystem.h>


#pragma comment(lib, "winmm.lib")

using namespace std;

uintptr_t baseOffset = 0x0236AD50;
uintptr_t offset1 = 0x8;
uintptr_t offset2 = 0xEC;

DWORD GetProcessIdByName(const wstring& processName) {
    DWORD pid = 0;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W entry;
        entry.dwSize = sizeof(PROCESSENTRY32W);

        if (Process32FirstW(snapshot, &entry)) {
            do {
                if (processName == entry.szExeFile) {
                    pid = entry.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snapshot, &entry));
        }
        CloseHandle(snapshot);
    }
    return pid;
}

uintptr_t GetModuleBase(DWORD pid, const wchar_t* moduleName) {
	uintptr_t baseAddress = 0;
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
	if (snapshot != INVALID_HANDLE_VALUE) {
		MODULEENTRY32W moduleEntry;
		moduleEntry.dwSize = sizeof(MODULEENTRY32W);
		if (Module32FirstW(snapshot, &moduleEntry)) {
			do {
				if (wcscmp(moduleEntry.szModule, moduleName) == 0) {
					baseAddress = (uintptr_t)moduleEntry.modBaseAddr;
					break;
				}
			} while (Module32NextW(snapshot, &moduleEntry));
		}
		CloseHandle(snapshot);
	}
	return baseAddress;
}

int main() {
    bool playing = false;
    DWORD pid = GetProcessIdByName(L"cs2.exe");
    if (pid != 0) {
        cout << "Found cs2: " << pid << std::endl;
    }
    else {
        cout << "Process not found" << std::endl;
    }

	HANDLE hProcess = OpenProcess(PROCESS_VM_READ, FALSE, pid);

	uintptr_t base = GetModuleBase(pid, L"client.dll");

    if (!base || !hProcess)
    {
        cout << "Error \n";
		return 1;
    }

    int value = 0;


	while (true) {
        uintptr_t ptr1 = 0;
        uintptr_t ptr2 = 0;

        if (!ReadProcessMemory(hProcess, (LPCVOID)(base + baseOffset),
            &ptr1, sizeof(ptr1), nullptr) ||

            !ReadProcessMemory(hProcess, (LPCVOID)(ptr1 + offset1),
                &ptr2, sizeof(ptr2), nullptr) ||

            !ReadProcessMemory(hProcess, (LPCVOID)(ptr2 + offset2),
                &value, sizeof(value), nullptr))
        {
            Sleep(150);
            continue;
        }
        if (value < 2 && value != -1)
        {
            if (!playing)
            {
                playing = PlaySound(TEXT("alert.wav"), NULL,
                    SND_FILENAME | SND_ASYNC | SND_LOOP);
            }

        }
        else if (playing)
        {
            PlaySound(NULL, NULL, 0);
			playing = false;
        }
        Sleep(150);
	}

    cout << value;

    return 0;
    
}
