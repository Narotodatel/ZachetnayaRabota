#include <windows.h>
#include <iostream>

using namespace std;

struct SharedData {
    double a;
    double b;
    double c;
    bool result;
};

int main() {
    setlocale(LC_ALL, "Russian");

    HANDLE hAddrMap = OpenFileMappingA(FILE_MAP_READ, FALSE, "Local\\TrianglePtrTransfer");
    if (!hAddrMap) {
        cout << "Ошибка получения адреса памяти от родителя! Код: " << GetLastError() << endl;
        system("pause");
        return 1;
    }

    LPVOID* pTransfer = (LPVOID*)MapViewOfFile(hAddrMap, FILE_MAP_READ, 0, 0, sizeof(LPVOID));
    SharedData* pData = reinterpret_cast<SharedData*>(*pTransfer);
    UnmapViewOfFile(pTransfer);
    CloseHandle(hAddrMap);

    HANDLE hDataReadyEvent = OpenEventA(EVENT_MODIFY_STATE, FALSE, "Local\\TriangleDataReady");
    HANDLE hResultReadyEvent = OpenEventA(SYNCHRONIZE, FALSE, "Local\\TriangleResultReady");

    if (!hDataReadyEvent || !hResultReadyEvent) {
        cout << "Ошибка открытия событий синхронизации! Код: " << GetLastError() << endl;
        system("pause");
        return 1;
    }

    cout << "=== ДОЧЕРНИЙ ПРОЦЕСС ===" << endl;
    cout << "Адрес рабочей памяти: 0x" << hex << pData << dec << endl;
    cout << "Введите длины трех сторон треугольника (a, b, c): ";
    cin >> pData->a >> pData->b >> pData->c;

    SetEvent(hDataReadyEvent);

    cout << "Ожидание ответа от родительского процесса..." << endl;
    WaitForSingleObject(hResultReadyEvent, INFINITE);

    if (pData->result) {
        cout << "Результат: ИЗ ЭТИХ СТОРОН МОЖНО ПОСТРОИТЬ ТРЕУГОЛЬНИК (True)." << endl;
    }
    else {
        cout << "Результат: ТРЕУГОЛЬНИК ПОСТРОИТЬ НЕЛЬЗЯ (False)." << endl;
    }

    CloseHandle(hDataReadyEvent);
    CloseHandle(hResultReadyEvent);

    system("pause");
    return 0;
}
