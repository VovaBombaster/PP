#include <windows.h>
#include <iostream>
#include <fstream>

// именованный mutex для синхронизации между процессами
const wchar_t* BALANCE_MUTEX_NAME = L"Global\\Lab5BalanceMutex"; // global -процесс виден во всех сессиях виндоус

int ReadBalance() 
{
    std::ifstream file("balance.txt");
    int balance = 0;
    if (file.is_open()) 
    {
        file >> balance;
        file.close();
    }
    return balance;
}

void WriteBalance(int balance) 
{
    std::ofstream file("balance.txt");
    if (file.is_open()) 
    {
        file << balance << std::endl;
        file.close();
    }
}

void Deposit(int amount) 
{
    HANDLE hMutex = OpenMutex(MUTEX_ALL_ACCESS, FALSE, BALANCE_MUTEX_NAME);
    WaitForSingleObject(hMutex, INFINITE);

    int balance = ReadBalance();
    balance += amount;
    Sleep(30); 
    WriteBalance(balance);
    std::cout << "[PID:" << GetCurrentProcessId() << "] deposit +" << amount
        << ", balance: " << balance << "\n";

    ReleaseMutex(hMutex);
    CloseHandle(hMutex);
}

void Withdraw(int amount) 
{
    HANDLE hMutex = OpenMutex(MUTEX_ALL_ACCESS, FALSE, BALANCE_MUTEX_NAME);
    WaitForSingleObject(hMutex, INFINITE);

    int balance = ReadBalance();
    if (balance < amount) 
    {
        std::cout << "[PID:" << GetCurrentProcessId() << "] cannot withdraw "
            << amount << ", balance: " << balance << "\n";
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
        return;
    }

    balance -= amount;
    Sleep(50); 
    WriteBalance(balance);
    std::cout << "[PID:" << GetCurrentProcessId() << "] withdraw -" << amount
        << ", balance: " << balance << "\n";

    ReleaseMutex(hMutex);
    CloseHandle(hMutex);
}

DWORD WINAPI ThreadProc(LPVOID param) 
{
    int type = static_cast<int>(reinterpret_cast<uintptr_t>(param));
    if (type == 1) Deposit(230);
    else Withdraw(1000);
    return 0;
}

int main() 
{
    // созд имен mutex (первый запуск его создаёт)
    HANDLE hMutex = CreateMutex(NULL, FALSE, BALANCE_MUTEX_NAME);
    if (!hMutex) return 1;
    CloseHandle(hMutex);

    // инициализация файла, если отсутствует
    // Инициализация балика под мьютексом — чтобы оба процесса видели одно состояние
    HANDLE hInit = OpenMutex(MUTEX_ALL_ACCESS, FALSE, BALANCE_MUTEX_NAME);
    WaitForSingleObject(hInit, INFINITE);

    std::ifstream check("balance.txt");
    if (!check.good()) 
    {
        std::ofstream init("balance.txt");
        init << "0\n";
        init.close();
    }
    check.close();

    ReleaseMutex(hInit);
    CloseHandle(hInit);

    SetProcessAffinityMask(GetCurrentProcess(), 1);

    HANDLE threads[50];
    for (int i = 0; i < 50; ++i) {
        int type = (i % 2 == 0) ? 1 : 2;
        threads[i] = CreateThread(NULL, 0, ThreadProc, (LPVOID)(uintptr_t)type, 0, NULL);
        if (i % 10 == 0) Sleep(100); 
    }

    WaitForMultipleObjects(50, threads, TRUE, INFINITE);

    // финальное чтение под мьютексом
    HANDLE hFinal = OpenMutex(MUTEX_ALL_ACCESS, FALSE, BALANCE_MUTEX_NAME);
    WaitForSingleObject(hFinal, INFINITE);
    std::cout << "\n[PID:" << GetCurrentProcessId() << "] final balance: "
        << ReadBalance() << "\n";
    ReleaseMutex(hFinal);
    CloseHandle(hFinal);

    std::cin.get();
    return 0;
}