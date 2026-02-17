#include <windows.h>
#include <string>
#include <iostream>
#include <fstream>

// глобальная критическая секция для защиты общего ресурса — файла balance.txt
CRITICAL_SECTION FileLockingCriticalSection;

// чтение баланса из файла (внутри крит секцпии)
int ReadFromFile() {
    //
    std::ifstream myfile("balance.txt");
    int result = 0;
    if (myfile.is_open()) {
        myfile >> result;
        myfile.close();
    }
    //
    return result;
}

// запись баланса в файл
void WriteToFile(int data) {
    //
    std::ofstream myfile("balance.txt");
    if (myfile.is_open()) {
        myfile << data << std::endl;
        myfile.close();
    }
    //
}

// пополнение счета
void Deposit(int money) {
    //теперь никто другой не может читать или писать баланс
    //
    EnterCriticalSection(&FileLockingCriticalSection);

    int balance = ReadFromFile();      
    balance += money;  
    Sleep(30);
    WriteToFile(balance);              

    printf("Balance after deposit: %d\n", balance);
    //
    //другие потоки могут продолжить работу
    LeaveCriticalSection(&FileLockingCriticalSection);
}

// снятие средств
void Withdraw(int money) {
    // Защищаем всю операцию т е  проверку и изменение и запись
    EnterCriticalSection(&FileLockingCriticalSection);

    int balance = ReadFromFile();

    if (balance < money) {
        printf("Cannot withdraw %d, current balance: %d\n", money, balance);
        // выходим даже при ошибке
        LeaveCriticalSection(&FileLockingCriticalSection);
        return;
    }

    //снятие
    balance -= money;

    Sleep(50);
    WriteToFile(balance);

    printf("Balance after withdraw: %d\n", balance);

    // освобождаем доступ
    LeaveCriticalSection(&FileLockingCriticalSection);
}

// точка входа для потока-депозита
DWORD WINAPI DoDeposit(LPVOID lpParameter) {
    int amount = static_cast<int>(reinterpret_cast<uintptr_t>(lpParameter));
    Deposit(amount);
    return 0; // ExitThread вызывается автоматически при return
}

// точка входа для потока-снятия
DWORD WINAPI DoWithdraw(LPVOID lpParameter) {
    int amount = static_cast<int>(reinterpret_cast<uintptr_t>(lpParameter));
    Withdraw(amount);
    return 0;
}

int main() {
    // дескриптор 50 потоков
    HANDLE handles[50];

    InitializeCriticalSection(&FileLockingCriticalSection);

    WriteToFile(0);

    // Привязываем процесс к первому CPU ядру 
    SetProcessAffinityMask(GetCurrentProcess(), 1);

    //Создаём 50 потоков:
    for (int i = 0; i < 50; i++) {
        if (i % 2 == 0) {
            handles[i] = CreateThread(
                NULL,                   // атрибуты без
                0,                      // размер стека 
                DoDeposit,             // функция потока
                (LPVOID)(uintptr_t)230, // Параметр: сумма депозита
                0,                      // Флаги — запускать сразу
                NULL                    // ID потока — не нужен
            );
        }
        else {
            handles[i] = CreateThread(
                NULL,
                0,
                DoWithdraw,
                (LPVOID)(uintptr_t)1000,
                0,
                NULL
            );
        }

        if (i % 10 == 0) Sleep(100);
    }

    // ждём завершения всех 50 потоков
    WaitForMultipleObjects(50, handles, TRUE, INFINITE);

    EnterCriticalSection(&FileLockingCriticalSection);
    int final = ReadFromFile();
    printf("\nFinal Balance: %d\n", final);
    LeaveCriticalSection(&FileLockingCriticalSection);

    DeleteCriticalSection(&FileLockingCriticalSection);

    getchar();
    return 0;
}