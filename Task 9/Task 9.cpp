#include <iostream>
#include <vector>
#include <iomanip>
#include <string>

using namespace std;

struct MemoryBlock {
    int id;     
    int size;   
    bool isFree;
};

vector<MemoryBlock> memory_pool;
int nextAllocId = 1;

void InitMemory(int totalSize) {
    memory_pool.clear();
    memory_pool.push_back({ 0, totalSize, true });
}

void PrintMemory(const string& title) {
    cout << "\n--- " << title << " ---" << endl;
    for (size_t i = 0; i < memory_pool.size(); ++i) {
        cout << "Блок " << i << ": Розмiр = " << setw(4) << memory_pool[i].size
            << ", Стан = " << (memory_pool[i].isFree ? "Вiльний" : "Зайнятий (ID " + to_string(memory_pool[i].id) + ")")
            << endl;
    }
}

// Функція видiлення пам'ятi
bool AllocateBestFit(int requestSize) {
    int bestIdx = -1;
    int minSizeDiff = 9999999; 

    for (size_t i = 0; i < memory_pool.size(); ++i) {
        if (memory_pool[i].isFree && memory_pool[i].size >= requestSize) {
            int diff = memory_pool[i].size - requestSize;
            if (diff < minSizeDiff) {
                minSizeDiff = diff;
                bestIdx = i;
            }
        }
    }

    if (bestIdx != -1) {
        int originalSize = memory_pool[bestIdx].size;

        memory_pool[bestIdx].isFree = false;
        memory_pool[bestIdx].size = requestSize;
        memory_pool[bestIdx].id = nextAllocId++;

        if (originalSize > requestSize) {
            MemoryBlock newFreeBlock = { 0, originalSize - requestSize, true };
            memory_pool.insert(memory_pool.begin() + bestIdx + 1, newFreeBlock);
        }
        cout << "Видiлено " << requestSize << " одиниць пам'ятi (ID " << memory_pool[bestIdx].id << ")." << endl;
        return true;
    }

    cout << "Недостатньо пам'ятi для видiлення " << requestSize << " одиниць!" << endl;
    return false;
}

// Функція визволення пам'яті
void FreeMemory(int allocId) {
    for (size_t i = 0; i < memory_pool.size(); ++i) {
        if (!memory_pool[i].isFree && memory_pool[i].id == allocId) {
            memory_pool[i].isFree = true;
            memory_pool[i].id = 0;
            cout << "Пам'ять (ID " << allocId << ") успiшно визволено." << endl;
            return;
        }
    }
    cout << "Блок з ID " << allocId << " не знайдено." << endl;
}

int main() {
    setlocale(LC_ALL, "Ukrainian");

    cout << "================ Моделювання Best Fit ================" << endl;

    InitMemory(1000);

    AllocateBestFit(200);
    AllocateBestFit(300);
    AllocateBestFit(100);
    AllocateBestFit(400);

    FreeMemory(2);
    FreeMemory(4);
    PrintMemory("Пам'ять перед новим видiленням (є 2 вiльних блоки: 300 та 400)");

    cout << "\nНамагаємося видiлити 250 одиниць " << endl;
    AllocateBestFit(250);

    PrintMemory("Пам'ять пiсля видiлення (Best Fit обрав блок 300, а не 400)");

    cout << "======================================================" << endl;

    return 0;
}