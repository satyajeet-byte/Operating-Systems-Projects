#ifndef SIMPLE_MULTITHREADER_H
#define SIMPLE_MULTITHREADER_H

#include <pthread.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace simple_multithreader {

struct thread_args {
    int start;
    int end;
    const std::function<void(int)> *lambda;
    std::exception_ptr error;
};

inline void *worker(void *data) {
    thread_args *args = static_cast<thread_args *>(data);
    try {
        for (int i = args->start; i < args->end; ++i)
            (*args->lambda)(i);
    } catch (...) {
        args->error = std::current_exception();
    }
    return nullptr;
}

inline void execute(int low, int high,
                    const std::function<void(int)> &lambda, int numThreads) {
    if (numThreads <= 0 || high < low || !lambda)
        throw std::invalid_argument("Invalid parallel_for arguments");

    const auto start = std::chrono::steady_clock::now();
    const std::int64_t count = static_cast<std::int64_t>(high) - low;
    const std::int64_t chunk = count / numThreads;
    const std::int64_t remainder = count % numThreads;

    std::vector<pthread_t> threads(numThreads - 1);
    std::vector<thread_args> args(numThreads);
    std::int64_t cursor = low;

    for (int i = 0; i < numThreads; ++i) {
        args[i].start = static_cast<int>(cursor);
        cursor += chunk + (i < remainder ? 1 : 0);
        args[i].end = static_cast<int>(cursor);
        args[i].lambda = &lambda;
    }

    for (int i = 0; i < numThreads - 1; ++i) {
        int status = pthread_create(&threads[i], nullptr, worker, &args[i + 1]);
        if (status != 0) {
            std::cerr << "pthread_create: " << std::system_category().message(status) << '\n';
            std::exit(EXIT_FAILURE);
        }
    }

    worker(&args[0]);

    for (pthread_t thread : threads) {
        int status = pthread_join(thread, nullptr);
        if (status != 0) {
            std::cerr << "pthread_join: " << std::system_category().message(status) << '\n';
            std::exit(EXIT_FAILURE);
        }
    }

    const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
    std::cout << "Total Execution Time: " << elapsed.count() << " seconds\n";

    for (const thread_args &arg : args)
        if (arg.error)
            std::rethrow_exception(arg.error);
}

}

inline void parallel_for(int low, int high,
                         std::function<void(int)> &&lambda, int numThreads) {
    simple_multithreader::execute(low, high, lambda, numThreads);
}

inline void parallel_for(int low1, int high1, int low2, int high2,
                         std::function<void(int, int)> &&lambda, int numThreads) {
    if (high2 < low2 || !lambda)
        throw std::invalid_argument("Invalid parallel_for arguments");

    simple_multithreader::execute(low1, high1, [&](int i) {
        for (int j = low2; j < high2; ++j)
            lambda(i, j);
    }, numThreads);
}

int user_main(int argc, char **argv);

int main(int argc, char **argv) {
    std::cout << "====== Welcome to Assignment-5 of the CSE231(A) ======\n";
    try {
        int result = user_main(argc, argv);
        std::cout << "====== Hope you enjoyed CSE231(A) ======\n";
        return result;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    } catch (...) {
        std::cerr << "Unhandled exception\n";
        return EXIT_FAILURE;
    }
}

#define main user_main
#endif
