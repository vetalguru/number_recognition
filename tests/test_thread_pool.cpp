// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>  // NOLINT(build/c++11)
#include <thread>  // NOLINT(build/c++11)
#include <vector>

#include "include/threadpool.hpp"

namespace {
constexpr std::size_t kLongWork = 1'000'000;
}  // namespace

class ThreadPoolTest : public ::testing::TestWithParam<unsigned> {
 protected:
    const std::thread::id m_mainThread = std::this_thread::get_id();
};

TEST_P(ThreadPoolTest, ProcessesEachIndexOnce) {
    ThreadPool pool(GetParam());
    EXPECT_EQ(pool.size(), GetParam());

    for (const std::size_t count : {0U, 1U, 2U, 3U, 7U, 100U}) {
        std::vector<int> calls(count, 0);
        pool.parallelFor(count, kLongWork,
                         [&](std::size_t aBegin, std::size_t aEnd) {
            for (std::size_t i = aBegin; i < aEnd; ++i) {
                ++calls[i];
            }
        });
        EXPECT_EQ(std::count(calls.begin(), calls.end(), 1),
                  static_cast<std::ptrdiff_t>(count));
    }
}

TEST_P(ThreadPoolTest, RunsManyShortJobs) {
    constexpr int jobs = 5000;
    constexpr std::size_t count = 16;
    ThreadPool pool(GetParam());
    std::vector<int> sums(count, 0);

    for (int job = 0; job < jobs; ++job) {
        pool.parallelFor(count, kLongWork,
                         [&](std::size_t aBegin, std::size_t aEnd) {
            for (std::size_t i = aBegin; i < aEnd; ++i) {
                sums[i] += job;
            }
        });
    }

    for (const int sum : sums) {
        EXPECT_EQ(sum, jobs * (jobs - 1) / 2);
    }
}

TEST_P(ThreadPoolTest, WakesUpSleepingThreads) {
    ThreadPool pool(GetParam());
    std::vector<int> calls(8, 0);
    for (int job = 0; job < 3; ++job) {
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        pool.parallelFor(calls.size(), kLongWork,
            [&](std::size_t aBegin, std::size_t aEnd) {
                for (std::size_t i = aBegin; i < aEnd; ++i) {
                    ++calls[i];
                }
            });
    }
    EXPECT_EQ(calls, std::vector<int>(calls.size(), 3));
}

TEST_P(ThreadPoolTest, RunsShortLoopsInOnePart) {
    ThreadPool pool(GetParam());
    int calls = 0;
    pool.parallelFor(100, 100, [&](std::size_t aBegin, std::size_t aEnd) {
        EXPECT_EQ(aBegin, 0U);
        EXPECT_EQ(aEnd, 100U);
        EXPECT_EQ(std::this_thread::get_id(), m_mainThread);
        ++calls;
    });
    EXPECT_EQ(calls, 1);
}

INSTANTIATE_TEST_SUITE_P(Threads, ThreadPoolTest, ::testing::Values(1, 2, 5));

TEST(ThreadPoolSizeTest, ZeroIsOneForEachCpu) {
    EXPECT_EQ(ThreadPool(0).size(),
              std::max(1U, std::thread::hardware_concurrency()));
}
