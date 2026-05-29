#include <windows.h>
#include <iostream>
#include <string>
#include <vector>

struct MailboxHeader {
    DWORD MessagesCount; 
    DWORD TotalSize;     
    DWORD MaxSize;       
    DWORD CRC32;        
};

class Mailbox {
private:
    std::wstring directoryPath;
    std::wstring filePath;

    DWORD CalculateCRC32(const std::vector<BYTE>& data) {
        DWORD crc = 0xFFFFFFFF;
        for (size_t i = 0; i < data.size(); i++) {
            crc ^= data[i];
            for (int j = 0; j < 8; j++) {
                if (crc & 1) crc = (crc >> 1) ^ 0xEDB88320;
                else         crc >>= 1;
            }
        }
        return ~crc;
    }

    void UpdateIntegrity() {
        HANDLE hFile = CreateFileW(filePath.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile == INVALID_HANDLE_VALUE) return;

        DWORD fileSize = GetFileSize(hFile, NULL);
        if (fileSize == INVALID_FILE_SIZE || fileSize == 0) {
            CloseHandle(hFile);
            return;
        }

        HANDLE hMap = CreateFileMappingW(hFile, NULL, PAGE_READWRITE, 0, 0, NULL);
        if (!hMap) { CloseHandle(hFile); return; }

        LPBYTE pData = (LPBYTE)MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
        if (!pData) { CloseHandle(hMap); CloseHandle(hFile); return; }

        std::vector<BYTE> buffer(pData, pData + fileSize);
        memset(buffer.data() + offsetof(MailboxHeader, CRC32), 0, sizeof(DWORD));

        DWORD newCRC = CalculateCRC32(buffer);

        memcpy(pData + offsetof(MailboxHeader, CRC32), &newCRC, sizeof(DWORD));

        UnmapViewOfFile(pData);
        CloseHandle(hMap);
        CloseHandle(hFile);
    }

    bool LoadMessages(MailboxHeader& header, std::vector<std::string>& messages) {
        HANDLE hFile = CreateFileW(filePath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile == INVALID_HANDLE_VALUE) return false;

        DWORD fileSize = GetFileSize(hFile, NULL);
        if (fileSize == 0 || fileSize == INVALID_FILE_SIZE) {
            CloseHandle(hFile);
            return false;
        }

        HANDLE hMap = CreateFileMappingW(hFile, NULL, PAGE_READONLY, 0, 0, NULL);
        if (!hMap) { CloseHandle(hFile); return false; }

        LPBYTE pData = (LPBYTE)MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, 0);
        if (!pData) { CloseHandle(hMap); CloseHandle(hFile); return false; }

        size_t offset = 0;
        memcpy(&header, pData + offset, sizeof(MailboxHeader));
        offset += sizeof(MailboxHeader);

        messages.clear();
        for (DWORD i = 0; i < header.MessagesCount; i++) {
            if (offset + sizeof(DWORD) > fileSize) break;

            DWORD msgSize = 0;
            memcpy(&msgSize, pData + offset, sizeof(DWORD));
            offset += sizeof(DWORD);

            if (offset + msgSize > fileSize) break;
            messages.push_back(std::string((char*)(pData + offset), msgSize));
            offset += msgSize;
        }

        UnmapViewOfFile(pData);
        CloseHandle(hMap);
        CloseHandle(hFile);
        return true;
    }

    bool SaveMessages(MailboxHeader& header, const std::vector<std::string>& messages) {
        header.MessagesCount = (DWORD)messages.size();
        header.TotalSize = 0;
        for (const auto& msg : messages) header.TotalSize += (DWORD)msg.size();
        header.CRC32 = 0;

        DWORD newFileSize = sizeof(MailboxHeader);
        for (const auto& msg : messages) {
            newFileSize += sizeof(DWORD) + (DWORD)msg.size();
        }

        HANDLE hFile = CreateFileW(filePath.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile == INVALID_HANDLE_VALUE) return false;

        HANDLE hMap = CreateFileMappingW(hFile, NULL, PAGE_READWRITE, 0, newFileSize, NULL);
        if (!hMap) { CloseHandle(hFile); return false; }

        LPBYTE pData = (LPBYTE)MapViewOfFile(hMap, FILE_MAP_WRITE, 0, 0, newFileSize);
        if (!pData) { CloseHandle(hMap); CloseHandle(hFile); return false; }

        size_t offset = 0;
        memcpy(pData + offset, &header, sizeof(MailboxHeader));
        offset += sizeof(MailboxHeader);

        for (const auto& msg : messages) {
            DWORD msgSize = (DWORD)msg.size();
            memcpy(pData + offset, &msgSize, sizeof(DWORD));
            offset += sizeof(DWORD);

            memcpy(pData + offset, msg.c_str(), msgSize);
            offset += msgSize;
        }

        UnmapViewOfFile(pData);
        CloseHandle(hMap);
        CloseHandle(hFile);

        UpdateIntegrity();
        return true;
    }

public:
    Mailbox(const std::wstring& dirName, DWORD maxSize) {
        directoryPath = dirName;
        filePath = directoryPath + L"\\mailbox.dat";
        CreateDirectoryW(directoryPath.c_str(), NULL);

        HANDLE hFile = CreateFileW(filePath.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile != INVALID_HANDLE_VALUE) {
            MailboxHeader header = { 0, 0, maxSize, 0 };
            DWORD bytesWritten = 0;
            WriteFile(hFile, &header, sizeof(MailboxHeader), &bytesWritten, NULL);
            CloseHandle(hFile);
            UpdateIntegrity();
        }
    }

    bool AddMessage(const std::string& body) {
        MailboxHeader header;
        std::vector<std::string> messages;
        if (!LoadMessages(header, messages)) return false;

        DWORD msgSize = (DWORD)body.size();
        if (header.TotalSize + msgSize > header.MaxSize) {
            std::cout << "-> Перевищено максимальний розмiр скриньки!\n";
            return false;
        }

        messages.push_back(body);
        return SaveMessages(header, messages);
    }

    void ReadMessages() {
        MailboxHeader header;
        std::vector<std::string> messages;
        if (!LoadMessages(header, messages)) {
            std::cout << "-> Неможливо вiдкрити скриньку.\n";
            return;
        }

        std::cout << "\n--- Вмiст поштової скриньки ---\n";
        std::cout << "Кiлькiсть листiв: " << header.MessagesCount << "\n";
        std::cout << "Зайнято: " << header.TotalSize << " / " << header.MaxSize << " байт\n";

        if (messages.empty()) {
            std::cout << "  (скринька порожня)\n";
        }
        for (size_t i = 0; i < messages.size(); i++) {
            std::cout << "[" << i + 1 << "] " << "(Розмiр: " << messages[i].size() << " байт): " << messages[i] << "\n";
        }
        std::cout << "-------------------------------\n";
    }

    void ReadMessage(int index) {
        MailboxHeader header;
        std::vector<std::string> messages;
        if (!LoadMessages(header, messages)) return;

        if (index < 1 || index >(int)messages.size()) {
            std::cout << "-> Невiрний номер листа.\n";
            return;
        }
        std::cout << "\n[" << index << "] " << "(Розмiр: " << messages[index - 1].size() << " байт): " << messages[index - 1] << "\n";
    }

    void ReadMessageWithDelete(int index) {
        MailboxHeader header;
        std::vector<std::string> messages;
        if (!LoadMessages(header, messages)) return;

        if (index < 1 || index >(int)messages.size()) {
            std::cout << "-> Невiрний номер листа.\n";
            return;
        }
        std::cout << "\n[" << index << "] " << "(Розмiр: " << messages[index - 1].size() << " байт): " << messages[index - 1] << "\n";
        messages.erase(messages.begin() + index - 1);
        SaveMessages(header, messages);
        std::cout << "-> Лист прочитано i видалено.\n";
    }

    void DeleteMessage(int index) {
        MailboxHeader header;
        std::vector<std::string> messages;
        if (!LoadMessages(header, messages)) return;

        if (index < 1 || index >(int)messages.size()) {
            std::cout << "-> Невiрний номер листа.\n";
            return;
        }
        messages.erase(messages.begin() + index - 1);
        SaveMessages(header, messages);
        std::cout << "-> Лист #" << index << " видалено.\n";
    }

    void DeleteAllMessages() {
        MailboxHeader header;
        std::vector<std::string> messages;
        if (!LoadMessages(header, messages)) return;

        messages.clear();
        SaveMessages(header, messages);
        std::cout << "-> Усi листи видалено.\n";
    }

    DWORD GetMessageCount() {
        MailboxHeader header;
        std::vector<std::string> messages;
        if (!LoadMessages(header, messages)) return 0;
        return header.MessagesCount;
    }

    bool VerifyIntegrity() {
        HANDLE hFile = CreateFileW(filePath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile == INVALID_HANDLE_VALUE) return false;

        DWORD fileSize = GetFileSize(hFile, NULL);
        if (fileSize == 0 || fileSize == INVALID_FILE_SIZE) { CloseHandle(hFile); return false; }

        HANDLE hMap = CreateFileMappingW(hFile, NULL, PAGE_READONLY, 0, 0, NULL);
        if (!hMap) { CloseHandle(hFile); return false; }

        LPBYTE pData = (LPBYTE)MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, 0);
        if (!pData) { CloseHandle(hMap); CloseHandle(hFile); return false; }

        std::vector<BYTE> buffer(pData, pData + fileSize);
        MailboxHeader* hdr = reinterpret_cast<MailboxHeader*>(buffer.data());
        DWORD storedCRC = hdr->CRC32;
        memset(buffer.data() + offsetof(MailboxHeader, CRC32), 0, sizeof(DWORD));

        bool isValid = (storedCRC == CalculateCRC32(buffer));

        UnmapViewOfFile(pData);
        CloseHandle(hMap);
        CloseHandle(hFile);

        return isValid;
    }

    static int GetTotalMailboxes() {
        WIN32_FIND_DATAW findData;
        int count = 0;
        HANDLE hFind = FindFirstFileW(L"*", &findData);
        if (hFind == INVALID_HANDLE_VALUE) return 0;
        do {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
            if (wcscmp(findData.cFileName, L".") == 0)  continue;
            if (wcscmp(findData.cFileName, L"..") == 0) continue;

            std::wstring check = std::wstring(findData.cFileName) + L"\\mailbox.dat";
            DWORD attr = GetFileAttributesW(check.c_str());
            if (attr != INVALID_FILE_ATTRIBUTES) count++;
        } while (FindNextFileW(hFind, &findData));
        FindClose(hFind);
        return count;
    }
};

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    std::wstring boxName;
    DWORD maxSize;

    std::cout << "=== Iнiцiалiзацiя поштової скриньки ===\n";
    std::cout << "Введiть назву каталогу для скриньки: ";
    std::wcin >> boxName;
    std::cout << "Введiть максимальний розмiр скриньки (байт): ";
    std::cin >> maxSize;

    Mailbox myBox(boxName, maxSize);
    std::cout << "Скриньку успiшно iнiцiалiзовано!\n";

    int choice = -1;
    while (choice != 0) {
        std::cout << "\n--- Меню керування ---\n";
        std::cout << "1. Додати лист\n";
        std::cout << "2. Прочитати всi листи\n";
        std::cout << "3. Прочитати лист за номером без видалення\n";
        std::cout << "4. Прочитати лист за номером з видаленням\n";
        std::cout << "5. Видалити лист за номером\n";
        std::cout << "6. Видалити всi листи\n";
        std::cout << "7. Кiлькiсть листiв\n";
        std::cout << "8. Кiлькiсть поштових скриньок у директорiї\n";
        std::cout << "9. Перевiрити цiлiснiсть (CRC-32)\n";
        std::cout << "0. Вихiд\n";
        std::cout << "Ваш вибiр: ";
        std::cin >> choice;

        if (choice == 1) {
            std::string body;
            std::cout << "Введiть текст листа: ";
            std::cin.ignore();
            std::getline(std::cin, body);
            if (myBox.AddMessage(body))
                std::cout << "-> Лист додано!\n";
        }
        else if (choice == 2) myBox.ReadMessages();
        else if (choice == 3) {
            int idx;
            std::cout << "Номер листа: ";
            std::cin >> idx;
            myBox.ReadMessage(idx);
        }
        else if (choice == 4) {
            int idx;
            std::cout << "Номер листа: ";
            std::cin >> idx;
            myBox.ReadMessageWithDelete(idx);
        }
        else if (choice == 5) {
            int idx;
            std::cout << "Номер листа для видалення: ";
            std::cin >> idx;
            myBox.DeleteMessage(idx);
        }
        else if (choice == 6) myBox.DeleteAllMessages();
        else if (choice == 7) std::cout << "-> Кiлькiсть листiв: " << myBox.GetMessageCount() << "\n";
        else if (choice == 8) std::cout << "-> Кiлькiсть скриньок: " << Mailbox::GetTotalMailboxes() << "\n";
        else if (choice == 9) {
            if (myBox.VerifyIntegrity()) std::cout << "-> Цiлiснiсть пiдтверджено, CRC збiгається!\n";
            else std::cout << "-> Данi пошкоджено!\n";
        }
        else if (choice != 0) std::cout << "-> Невiрний вибiр.\n";
    }

    std::cout << "Роботу завершено.\n";
    return 0;
}