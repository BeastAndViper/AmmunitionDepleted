#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <iostream>
#include <mmsystem.h>


#pragma comment(lib, "winmm.lib")


using namespace std;

uintptr_t baseOffset = 0x0236AD50;
uintptr_t dwLocalPlayerPawn = 0x255EAB8;
uintptr_t weaponServices = 0x12F0;
uintptr_t activeWeapon = 0x60;
uintptr_t entityList = 0x27145B0;
uintptr_t offset1 = 0x8;
uintptr_t offset2 = 0xEC;
uintptr_t attributeManager = 0x1290;
uintptr_t item = 0x50;
uintptr_t defIndex = 0x1BA;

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
		uintptr_t pawn = 0;
		uintptr_t weapon = 0;
        uint32_t handle = 0;
		uintptr_t enList = 0;
		uintptr_t page = 0;
        uintptr_t gun = 0;
        uint16_t id = 0;
		ReadProcessMemory(hProcess, (LPCVOID)(base + dwLocalPlayerPawn), &pawn, sizeof(pawn), nullptr);
		ReadProcessMemory(hProcess, (LPCVOID)(pawn + weaponServices), &weapon, sizeof(weapon), nullptr);
        ReadProcessMemory(hProcess, (LPCVOID)(weapon + activeWeapon), &handle, sizeof(handle), nullptr);
		ReadProcessMemory(hProcess, (LPCVOID)(base + entityList), &enList, sizeof(enList), nullptr);
        uint32_t index = handle & 0x7FFF;
        uintptr_t pageNumber = index / 512;
		ReadProcessMemory(hProcess, (LPCVOID)(enList + 0x10 + 8 * pageNumber), &page, sizeof(page), nullptr);
		uintptr_t slot = index % 512;
		uintptr_t slotPage = page + 0x70 * slot;
		ReadProcessMemory(hProcess, (LPCVOID)(slotPage), &gun, sizeof(gun), nullptr);
		ReadProcessMemory(hProcess, (LPCVOID)(gun + attributeManager + item + defIndex), &id, sizeof(id), nullptr);
		cout << dec << id << std::endl;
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

        bool quiet = (id == 0 || id == 31 || (id >= 41 && id <= 49) || id == 57 || id == 59 || id >= 500);
        if (value < 2 && value != -1 && !quiet)
        {
            if (!playing)
            {
				cout << value << std::endl;
                playing = PlaySound(TEXT("alert.wav"), NULL,
                    SND_FILENAME | SND_ASYNC | SND_LOOP);
            }

        }
        else if (playing || id == 31)
        {
            PlaySound(NULL, NULL, 0);
			playing = false;
        }
        Sleep(150);
	}

    cout << value;

    return 0;
    
}
