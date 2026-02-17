#include <iostream>
#include <vector>
#include <omp.h>
#include <time.h>
#include <chrono>

void multiplyMatrices(const std::vector<std::vector<double>>& A,
    const std::vector<std::vector<double>>& B,
    std::vector<std::vector<double>>& C,
    int N) 
{
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            C[i][j] = 0.0;

//#pragma omp parallel for
    for (int i = 0; i < N; ++i) 
    {
        for (int j = 0; j < N; ++j) 
        {
            double sum = 0.0;
            for (int k = 0; k < N; ++k) 
            {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}

int main() {
    const int N = 1000; 

    std::vector<std::vector<double>> A(N, std::vector<double>(N));
    std::vector<std::vector<double>> B(N, std::vector<double>(N));
    std::vector<std::vector<double>> C(N, std::vector<double>(N));

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) 
        {
            A[i][j] = i + j + 1;   
            B[i][j] = i * j + 1;   
        }
    auto start = std::chrono::high_resolution_clock::now();
    multiplyMatrices(A, B, C, N);
    auto end = std::chrono::high_resolution_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::cout << ms << "ms";
    return 0;
}

//чтобы вычислить элемент новой матрицы  например  c[i][j] надо взять и перемножить i строку А yа j столбец B
//поэтому вычисления отдельных элементов не зависяят друг от друга и перед первым циклом for делаем распалелирвоание потоков в кажом из которых будет вычисляться элемент определнный 
//и никакие потоки не пишут в одну ячейку - гонки нету, а читают константые вектора