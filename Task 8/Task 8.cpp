#include <windows.h>
#include <iostream>
#include <iomanip>

using namespace std;

// Функція для підрахунку кількості вільних блоків
void PrintFreeBlocksInfo(const char* label) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    unsigned char* addr = (unsigned char*)si.lpMinimumApplicationAddress;
    unsigned char* maxAddr = (unsigned char*)si.lpMaximumApplicationAddress;
    MEMORY_BASIC_INFORMATION mbi;
    int freeBlocksCount = 0;

    while (addr < maxAddr) {
        if (VirtualQuery(addr, &mbi, sizeof(mbi)) == 0) break;
        if (mbi.State == MEM_FREE) {
            freeBlocksCount++;
        }
        addr += mbi.RegionSize;
    }
    cout << label << " -> Кiлькiсть вiльних блокiв у системi: " << freeBlocksCount << endl;
}

int main() {
    setlocale(LC_ALL, "Ukrainian");

    cout << "================ Дослiдження VirtualAlloc ================" << endl;

    PrintFreeBlocksInfo("До видiлення пам'ятi");

    SIZE_T allocSize = 50 * 1024 * 1024;
    cout << "\nВидiляємо 50 МБ пам'ятi за допомогою VirtualAlloc..." << endl;

    void* allocatedMemory = VirtualAlloc(NULL, allocSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

    if (allocatedMemory != NULL) {
        cout << "Пам'ять видiлена за адресою: 0x" << hex << (uintptr_t)allocatedMemory << dec << endl;
    }
    else {
        cerr << "Не вдалося видiлити пам'ять!" << endl;
        return 1;
    }

    PrintFreeBlocksInfo("\nПiсля видiлення пам'ятi");

    VirtualFree(allocatedMemory, 0, MEM_RELEASE);
    cout << "\nПам'ять успiшно звiльнено (VirtualFree)." << endl;

    cout << "==========================================================" << endl;

    return 0;
}