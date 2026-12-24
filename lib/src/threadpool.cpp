// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include "include/threadpool.hpp"

#include <algorithm>
#include <mutex>  // NOLINT(build/c++11)

namespace {
constexpr int kSpins = 4000;

unsigned threadCount(unsigned aRequested) {
    if (aRequested != 0) {
        return aRequested;
    }
    return std::max(1U, std::thread::hardware_concurrency());
}
}  // namespace

ThreadPool::ThreadPool(unsigned aThreads) {
    const unsigned workers = threadCount(aThreads) - 1;
    m_threads.reserve(workers);
    for (unsigned i = 0; i < workers; ++i) {
        m_threads.emplace_back([this, i] { work(i + 1); });
    }
}

ThreadPool::~ThreadPool() {
    {
        const std::lock_guard<std::mutex> lock(m_mutex);
        m_stop = true;
    }
    m_wakeUp.notify_all();
    for (auto& thread : m_threads) {
        thread.join();
    }
}

unsigned ThreadPool::size() const noexcept {
    return static_cast<unsigned>(m_threads.size()) + 1;
}

void ThreadPool::parallelFor(std::size_t aCount, const Body& aBody) {
    if (m_threads.empty() || aCount < 2) {
        aBody(0, aCount);
        return;
    }

    m_body = &aBody;
    m_count = aCount;
    m_running = static_cast<unsigned>(m_threads.size());
    {
        const std::lock_guard<std::mutex> lock(m_mutex);
        ++m_job;
    }
    m_wakeUp.notify_all();

    runPart(0);

    for (int spins = 0; m_running != 0; ++spins) {
        if (spins > kSpins) {
            std::this_thread::yield();
        }
    }
}

void ThreadPool::work(unsigned aIndex) {
    std::uint64_t done = 0;
    while (true) {
        for (int i = 0; i < kSpins && m_job == done && !m_stop; ++i) {
        }
        if (m_job == done) {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_wakeUp.wait(lock, [&] { return m_stop || m_job != done; });
        }
        if (m_stop) {
            return;
        }
        ++done;
        runPart(aIndex);
        --m_running;
    }
}

void ThreadPool::runPart(unsigned aIndex) const {
    const std::size_t parts = size();
    const std::size_t begin = m_count * aIndex / parts;
    const std::size_t end = m_count * (aIndex + 1) / parts;
    if (begin < end) {
        (*m_body)(begin, end);
    }
}
