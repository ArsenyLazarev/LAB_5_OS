#include "pch.h"
#include <gtest/gtest.h>
#include "../Server/ThreadSafeEmployees.h"
#include <chrono>
#include <thread>

TEST(PerformanceTest, SimpleConcurrentReads) {
    ThreadSafeEmployees db;

    for (int i = 1; i <= 10; ++i) {
        Employee emp{};
        emp.num = i;
        sprintf_s(emp.name, "Emp%d", i);
        emp.hours = i * 10.0;
        db.add_employee(emp);
    }

    const int num_threads = 4;
    std::vector<std::thread> threads;
    std::atomic<int> success_count{ 0 };

    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&, t]() {
            for (int i = 0; i < 5; ++i) {
                Employee emp;
                int emp_id = (t + i) % 10 + 1;
                if (db.read_employee(emp_id, emp)) {
                    success_count++;
                }
            }
            });
    }

    for (auto& t : threads) {
        t.join();
    }

    EXPECT_EQ(success_count.load(), num_threads * 5);
}