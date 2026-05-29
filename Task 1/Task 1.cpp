#include <iostream>
#include <vector>
#include <algorithm>
#include <windows.h>

using namespace std;

// Функція для моделювання алгоритму FIFO
int pageFaultsFIFO(const vector<int>& pages, int capacity) {
    vector<int> memory;
    int faults = 0;
    int oldest_index = 0;

    for (int page : pages) {
        auto it = find(memory.begin(), memory.end(), page);

        if (it == memory.end()) {
            faults++;
            if (memory.size() < capacity) {
                memory.push_back(page);
            }
            else {
                memory[oldest_index] = page;
                oldest_index = (oldest_index + 1) % capacity;
            }
        }
    }
    return faults;
}

// Функція для моделювання алгоритму LRU
int pageFaultsLRU(const vector<int>& pages, int capacity) {
    vector<int> memory;
    int faults = 0;

    for (int page : pages) {
        auto it = find(memory.begin(), memory.end(), page);

        if (it == memory.end()) {
            faults++;
            if (memory.size() < capacity) {
                memory.push_back(page);
            }
            else {
                memory.erase(memory.begin());
                memory.push_back(page);
            }
        }
        else {
            memory.erase(it);
            memory.push_back(page);
        }
    }
    return faults;
}

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    vector<int> pages = { 7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1 };
    int capacity = 3;

    cout << "Послідовність звернень до сторінок: ";
    for (int p : pages) cout << p << " ";
    cout << "\nКiлькiсть кадрiв пам'ятi: " << capacity << "\n\n";

    int faultsFIFO = pageFaultsFIFO(pages, capacity);
    int faultsLRU = pageFaultsLRU(pages, capacity);

    cout << "Кiлькiсть вивантажень/завантажень для алгоритму FIFO: " << faultsFIFO << endl;
    cout << "Кiлькiсть вивантажень/завантажень для алгоритму LRU: " << faultsLRU << endl;

    return 0;
}