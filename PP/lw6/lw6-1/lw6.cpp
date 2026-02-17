#define _USE_MATH_DEFINES
#include <iostream>
#include <chrono>
#include <cmath>
#include <omp.h>
#include <cstdlib>

// 1. последовательный for
double computePiSequential(long long n) 
{
    double sum = 0.0;

    for (long long k = 0; k < n; ++k) 
    {
        double sign;
        if (k % 2 == 0) 
        {
            sign = 1.0;   
        }
        else 
        {
            sign = -1.0;  
        }
        double denominator = 2.0 * k + 1.0;
        double term = sign / denominator;

        sum += term;
    }
    return 4.0 * sum;
}

// 2. параллельный for, неправильно -происходит гонка данных
double computePiParallelRace(long long n) 
{
    double sum = 0.0;
#pragma omp parallel for // разделить итерации между несколькими потоками 
    for (long long k = 0; k < n; ++k) 
    {
        double sign;
        if (k % 2 == 0)
        {
            sign = 1.0;
        }
        else
        {
            sign = -1.0;
        }
        double denominator = 2.0 * k + 1.0;
        double term = sign / denominator;
        sum += term; //  все потоки пишут в одну переменную - поэтому гонка
    }
    return 4.0 * sum;
}

// 3. atomic (медленно)
double computePiParallelAtomic(long long n) 
{
    double sum = 0.0;
#pragma omp parallel for
    for (long long k = 0; k < n; ++k) 
    {
        double sign;
        if (k % 2 == 0)
        {
            sign = 1.0;
        }
        else
        {
            sign = -1.0;
        }
        double denominator = 2.0 * k + 1.0;
        double term = sign / denominator;
#pragma omp atomic //одна операция присваивания будет выполнена атомарно
        sum += term; // чтение сложение запись одно целое - типо как транзакция
    }
    return 4.0 * sum;
}

// 4. reduction
double computePiParallelReduction(long long n) 
{
    double sum = 0.0;
#pragma omp parallel for reduction(+:sum) // sum - приватная переменная дял каждого потока - каждый поток считает свою сумму - в конце сложение 
    for (long long k = 0; k < n; ++k) {
        double sign;
        if (k % 2 == 0)
        {
            sign = 1.0;
        }
        else
        {
            sign = -1.0;
        }
        double denominator = 2.0 * k + 1.0;
        double term = sign / denominator;
        sum += term; //каждый поток будет со своей sum
    }
    return 4.0 * sum;
}


template<typename F>
void measureTime(F func, const std::string& name, long long n) 
{
    auto start = std::chrono::high_resolution_clock::now();
    double pi = func(n);
    auto end = std::chrono::high_resolution_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    std::cout << name << ": PI = " << pi << ", time = " << ms << " ms\n";
}

int main() {
    const long long N = 100'000'000;

    measureTime(computePiSequential, "1. последовательный for", N);
    measureTime(computePiParallelRace, "2. параллельный for (гонка)", N);
    measureTime(computePiParallelAtomic, "3. parallel + atomic", N);
    measureTime(computePiParallelReduction, "4. parallel + reduction", N);

    std::cout << "\nТочное значение PI: " << M_PI << "\n";
    system("pause");
    return 0;
}