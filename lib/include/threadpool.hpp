// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#ifndef LIB_INCLUDE_THREADPOOL_HPP_
#define LIB_INCLUDE_THREADPOOL_HPP_

#include <atomic>
#include <condition_variable>  // NOLINT(build/c++11)
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>  // NOLINT(build/c++11)
#include <thread>  // NOLINT(build/c++11)
#include <vector>

// Splits loops between a fixed set of threads. The training runs thousands of
// short loops per second, so idle threads spin for a moment before they sleep.
class ThreadPool final {
 public:
    // Gets the half-open range of indexes to process. Must not throw.
    using Body = std::function<void(std::size_t, std::size_t)>;

    // The calling thread works too, so aThreads - 1 threads are started.
    // 0 means one thread for each CPU.
    explicit ThreadPool(unsigned aThreads);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&&) = delete;
    ThreadPool& operator=(ThreadPool&&) = delete;

    unsigned size() const noexcept;

    // Calls aBody for parts of [0, aCount) and returns when all are done.
    // aWork is the number of simple operations in the whole loop: short loops
    // run in the calling thread, waking up the others would take longer.
    void parallelFor(std::size_t aCount, std::size_t aWork, const Body& aBody);

 private:
    void work(unsigned aIndex);
    void runPart(unsigned aIndex) const;

    std::vector<std::thread> m_threads;
    std::mutex m_mutex;
    std::condition_variable m_wakeUp;
    std::atomic<std::uint64_t> m_job{0};
    std::atomic<unsigned> m_running{0};
    std::atomic<bool> m_stop{false};

    // Written only while no job runs
    const Body* m_body = nullptr;
    std::size_t m_count = 0;
};

#endif  // LIB_INCLUDE_THREADPOOL_HPP_
