#include <string>
#include <Windows.h>
#include <tchar.h>
#include <exception>
#include <vector>
#include <iostream>

DWORD WINAPI ThreadProc(CONST LPVOID lpParam)
{
    int threadNumber = *(int*)lpParam;
    std::cout << "Поток #" << threadNumber << " выполняет свою работу\n";
    delete (int*)lpParam; // освобождаем память
    return 0;
}

int _tmain(int argc, _TCHAR* argv[])
{
    if (argc != 2)
    {
        std::cout << "Вид: lw1.exe <количество потоков>\n";
        return 1;
    }

    try
    {
        int threadsAmount = std::stoi(argv[1]);
        std::vector<HANDLE> handles(threadsAmount);

        for (int i = 0; i < threadsAmount; i++)
        {
            // выделяем память для каждого номера
            int* threadNumber = new int(i + 1);
            handles[i] = CreateThread(NULL, 0, &ThreadProc, threadNumber, 0, NULL);

            if (handles[i] == NULL)
            {
                delete threadNumber; // если поток не создался
                throw std::runtime_error("Failed to create thread");
            }
        }

        WaitForMultipleObjects(threadsAmount, handles.data(), TRUE, INFINITE);

        // закрываем хэндлы
        for (auto& handle : handles)
        {
            CloseHandle(handle);
        }
    }
    catch (const std::exception& e)
    {
        std::cout << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}