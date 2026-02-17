#include <windows.h>
#include <fstream>
#include <vector>

#pragma comment(lib, "winmm.lib")

DWORD startTime = 0;

DWORD WINAPI threadFunc(LPVOID param) {
    int threadNum = (int)(INT_PTR)param;

    char filename[20];
    sprintf_s(filename, "thread_%d.txt", threadNum);
    std::ofstream file(filename);

    for (int i = 0; i < 50; i++) {
        DWORD currentTime = timeGetTime() - startTime;
        file << threadNum << "|" << currentTime << std::endl;

        // полезная нагрузка
        double result = 0.0;
        for (int j = 0; j < 10000000; j++) {
            result += sin(j * 0.001) * cos(j * 0.001);
        }

        Sleep(10);
    }

    file.close();
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        return 1;
    }

    int numThreads = atoi(argv[1]);
    int priorityThread = (argc == 3) ? atoi(argv[2]) : -1;

    startTime = timeGetTime();
    std::vector<HANDLE> threads(numThreads);

    for (int i = 0; i < numThreads; i++) {
        threads[i] = CreateThread(NULL, 0, threadFunc, (LPVOID)(INT_PTR)(i + 1), 0, NULL);

        if (priorityThread == i + 1) {
            SetThreadPriority(threads[i], THREAD_PRIORITY_HIGHEST);
        }
    }

    WaitForMultipleObjects(numThreads, threads.data(), TRUE, INFINITE);

    for (HANDLE h : threads) {
        CloseHandle(h);
    }

    return 0;
}