#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <iomanip>
#include <random>
#include <algorithm>
#include <limits>
#include <cmath>
#include <sstream>

class ParallelVectorSum 
{
private:
    static void partialSum(const std::vector<double>& a,
        const std::vector<double>& b,
        std::vector<double>& result,
        size_t start, size_t end) 
    {
        for (size_t i = start; i < end; ++i) 
        {
            result[i] = a[i] + b[i];
        }
    }

    static long long parallelSum(const std::vector<double>& a,
        const std::vector<double>& b,
        std::vector<double>& result,
        int num_threads) 
    {
        std::vector<std::thread> threads;
        size_t chunk_size = a.size() / num_threads;
        size_t remainder = a.size() % num_threads;

        auto start_time = std::chrono::high_resolution_clock::now();

        size_t start = 0;
        for (int i = 0; i < num_threads; ++i) 
        {
            size_t end = start + chunk_size + (i < static_cast<int>(remainder) ? 1 : 0);
            threads.emplace_back(partialSum, std::ref(a), std::ref(b),
                std::ref(result), start, end);
            start = end;
        }

        for (auto& t : threads) 
        {
            t.join();
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        return std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();
    }

    static std::vector<double> generateRandomVector(size_t size) 
    {
        std::vector<double> vec(size);
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<> dis(1.0, 100.0);

        for (auto& val : vec) 
        {
            val = dis(gen);
        }
        return vec;
    }

public:
    static void runBenchmark() 
    {
        unsigned int hardware_cores = std::thread::hardware_concurrency();
        std::cout << hardware_cores << std::endl;
        std::cout << std::endl;

        std::vector<size_t> sizes = { 1000, 10000, 100000, 1000000 };
        std::vector<int> thread_counts = { 1, 2, 4, 8, 16 };

        std::vector<std::vector<double>> results_table(thread_counts.size(),
            std::vector<double>(sizes.size()));

        for (size_t size_idx = 0; size_idx < sizes.size(); ++size_idx) 
        {
            size_t size = sizes[size_idx];

            auto a = generateRandomVector(size);
            auto b = generateRandomVector(size);
            std::vector<double> result_par(size);

            for (size_t thr_idx = 0; thr_idx < thread_counts.size(); ++thr_idx) 
            {
                int num_threads = thread_counts[thr_idx];

                const int runs = 5;
                long long total_time_us = 0;

                for (int run = 0; run < runs; ++run) 
                {
                    std::fill(result_par.begin(), result_par.end(), 0.0);
                    long long par_time = parallelSum(a, b, result_par, num_threads);
                    total_time_us += par_time;
                }

                double avg_time_sec = (total_time_us / static_cast<double>(runs)) / 1000000.0;
                results_table[thr_idx][size_idx] = avg_time_sec;
            }
        }

        std::cout << std::left << std::setw(10) << "Threads";
        for (size_t size : sizes) 
        {
            std::cout << std::right << std::setw(12) << size;
        }
        std::cout << std::endl;

        std::cout << std::string(10 + 12 * sizes.size(), '-') << std::endl;

        
        for (size_t thr_idx = 0; thr_idx < thread_counts.size(); ++thr_idx) 
        {
            std::cout << std::left << std::setw(10) << thread_counts[thr_idx];
            for (size_t size_idx = 0; size_idx < sizes.size(); ++size_idx) 
            {
                std::stringstream ss;
                ss << std::fixed << std::setprecision(6) << results_table[thr_idx][size_idx] << " s";
                std::cout << std::right << std::setw(12) << ss.str();
            }
            std::cout << std::endl;
        }
    }
};

int main(int argc, char** argv) 
{
    try 
    {
        ParallelVectorSum::runBenchmark();
    }
    catch (const std::exception& e) 
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return EXIT_SUCCESS;
}