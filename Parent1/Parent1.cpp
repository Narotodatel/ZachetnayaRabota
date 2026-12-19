#include <windows.h>
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

struct SharedData {
    double a;
    double b;
    double c;
    bool result;
};

bool CanFormTriangle(double a, double b, double c) {
    if (a <= 0 || b <= 0 || c <= 0) {
        return false;
    }
    if (a >= b + c || b >= a + c || c >= a + b) {
        return false;
    }
    return true;
}

int main() {
    setlocale(LC_ALL, "Russian");

    HANDLE hDataReadyEvent = CreateEventA(NULL, FALSE, FALSE, "Local\\TriangleDataReady");
    HANDLE hResultReadyEvent = CreateEventA(NULL, FALSE, FALSE, "Local\\TriangleResultReady");

    if (!hDataReadyEvent || !hResultReadyEvent) {
        cout << "Ошибка создания событий! Код: " << GetLastError() << endl;
        system("pause");
        return 1;
    }

    char exePath[MAX_PATH];
    GetModuleFileNameA(NULL, exePath, MAX_PATH);
    string dirPath(exePath);
    dirPath = dirPath.substr(0, dirPath.find_last_of("\\/"));
    string childPath = dirPath + "\\Child1.exe";

    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi;

    if (!CreateProcessA(childPath.c_str(), NULL, NULL, NULL, FALSE, CREATE_NEW_CONSOLE | CREATE_SUSPENDED, NULL, NULL, &si, &pi)) {
        cout << "Не удалось запустить Child1.exe! Код ошибки: " << GetLastError() << endl;
        system("pause");
        return 1;
    }

    LPVOID pRemoteMem = VirtualAllocEx(pi.hProcess, NULL, sizeof(SharedData), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pRemoteMem) {
        cout << "Ошибка VirtualAllocEx! Код: " << GetLastError() << endl;
        TerminateProcess(pi.hProcess, 1);
        system("pause");
        return 1;
    }

    HANDLE hAddrMap = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(LPVOID), "Local\\TrianglePtrTransfer");
    LPVOID* pTransfer = (LPVOID*)MapViewOfFile(hAddrMap, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(LPVOID));
    *pTransfer = pRemoteMem;

    cout << "=== РОДИТЕЛЬСКИЙ ПРОЦЕСС ===" << endl;
    cout << "Выделена память в дочернем процессе по адресу: 0x" << hex << pRemoteMem << dec << endl;
    cout << "Ожидание ввода данных в дочернем окне..." << endl;

    ResumeThread(pi.hThread);

    WaitForSingleObject(hDataReadyEvent, INFINITE);

    SharedData localData;
    SIZE_T bytesRead;
    if (ReadProcessMemory(pi.hProcess, pRemoteMem, &localData, sizeof(SharedData), &bytesRead)) {
        cout << "Получены стороны: a = " << localData.a << ", b = " << localData.b << ", c = " << localData.c << endl;

        localData.result = CanFormTriangle(localData.a, localData.b, localData.c);
        cout << "Результат вычислений: " << (localData.result ? "True (можно построить)" : "False (нельзя построить)") << endl;

        SIZE_T bytesWritten;
        WriteProcessMemory(pi.hProcess, pRemoteMem, &localData, sizeof(SharedData), &bytesWritten);

        SetEvent(hResultReadyEvent);
    }
    else {
        cout << "Ошибка ReadProcessMemory! Код: " << GetLastError() << endl;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);

    UnmapViewOfFile(pTransfer);
    CloseHandle(hAddrMap);
    VirtualFreeEx(pi.hProcess, pRemoteMem, 0, MEM_RELEASE);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hDataReadyEvent);
    CloseHandle(hResultReadyEvent);

    cout << "Работа завершена." << endl;
    system("pause");
    return 0;
}
