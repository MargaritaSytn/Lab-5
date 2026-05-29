#include <windows.h>
#include <iostream>

using namespace std;

int main() {
    setlocale(LC_ALL, "Ukrainian");

    // Отримання загальної системної інформації
    SYSTEM_INFO si;
    GetSystemInfo(&si);

    cout << "================ Системна iнформацiя Програма 2 ================" << endl;
    cout << "Розмiр сторiнки: " << si.dwPageSize << " байт" << endl;
    cout << "Мiнiмальна адреса додатку: " << si.lpMinimumApplicationAddress << endl;
    cout << "Максимальна адреса додатку: " << si.lpMaximumApplicationAddress << endl;
    cout << "Гранулярнiсть видiлення: " << si.dwAllocationGranularity << " байт" << endl;
    cout << "Кiлькiсть процесорiв у системi: " << si.dwNumberOfProcessors << endl;
    cout << "=====================================================================\n" << endl;

    // Отримання інформації про стан пам'яті
    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(memStatus);

    if (GlobalMemoryStatusEx(&memStatus)) {
        cout << "================ Стан пам'ятi Програма 2 ================" << endl;
        cout << "Вiдсоток завантаження оперативної пам'ятi: " << memStatus.dwMemoryLoad << " %" << endl;
        cout << "Всього фiзичної пам'ятi: " << memStatus.ullTotalPhys / (1024 * 1024) << " МБ" << endl;
        cout << "Доступно фiзичної пам'ятi: " << memStatus.ullAvailPhys / (1024 * 1024) << " МБ" << endl;
        cout << "Всього вiртуальної пам'ятi: " << memStatus.ullTotalVirtual / (1024 * 1024) << " МБ" << endl;
        cout << "Доступно вiртуальної пам'ятi: " << memStatus.ullAvailVirtual / (1024 * 1024) << " МБ" << endl;
        cout << "Всього у файлi пiдкачки: " << memStatus.ullTotalPageFile / (1024 * 1024) << " МБ" << endl;
        cout << "Доступно у файлi пiдкачки: " << memStatus.ullAvailPageFile / (1024 * 1024) << " МБ" << endl;
        cout << "=====================================================================\n" << endl;
    }
    else {
        cerr << "Помилка виклику GlobalMemoryStatusEx!" << endl;
    }

    HMODULE hModule = GetModuleHandle(NULL);
    cout << "Адреса початку завантаження програми в пам'ять (Base Address): " << hModule << endl;

    return 0;
}