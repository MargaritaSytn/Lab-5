#include <windows.h>
#include <iostream>
#include <iomanip>

using namespace std;

int main() {
    setlocale(LC_ALL, "Ukrainian");

    // Отримуємо системну інформацію для визначення меж адресного простору
    SYSTEM_INFO si;
    GetSystemInfo(&si);

    unsigned char* addr = (unsigned char*)si.lpMinimumApplicationAddress;
    unsigned char* maxAddr = (unsigned char*)si.lpMaximumApplicationAddress;

    cout << "================ Список вiльних блокiв пам'ятi ================" << endl;
    cout << left << setw(18) << "Початкова адреса" << " | " << setw(15) << "Розмiр (байт)" << " | Розмiр (КБ)" << endl;
    cout << "----------------------------------------------------------------" << endl;

    MEMORY_BASIC_INFORMATION mbi;
    int freeBlocksCount = 0;

    // Цикл ітерації по всьому адресному простору процесу
    while (addr < maxAddr) {
        size_t result = VirtualQuery(addr, &mbi, sizeof(mbi));
        if (result == 0) {
            break; 
        }

        if (mbi.State == MEM_FREE) {
            freeBlocksCount++;
            cout << "0x" << setfill('0') << setw(16) << hex << (uintptr_t)mbi.BaseAddress << " | "
                << setfill(' ') << dec << setw(15) << mbi.RegionSize << " | "
                << mbi.RegionSize / 1024 << " КБ" << endl;
        }

        addr += mbi.RegionSize;
    }

    cout << "----------------------------------------------------------------" << endl;
    cout << "Всього знайдено вiльних блокiв: " << dec << freeBlocksCount << endl;
    cout << "================================================================" << endl;

    return 0;
}