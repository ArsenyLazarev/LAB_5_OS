#include "pch.h"
#include <gtest/gtest.h>
#include "../Server/ThreadSafeEmployees.h"
#include <thread>
#include <vector>
#include <atomic>

class ThreadSafeEmployeesTest : public ::testing::Test {
protected:
    void SetUp() override {
        db = std::make_unique<ThreadSafeEmployees>();
    }

    void TearDown() override {
        db.reset();
    }

    std::unique_ptr<ThreadSafeEmployees> db;

    Employee create_employee(int id, const std::string& name, double hours) {
        Employee emp{};
        emp.num = id;
        strcpy_s(emp.name, name.c_str());
        emp.hours = hours;
        return emp;
    }
};

// Базовые тесты
TEST_F(ThreadSafeEmployeesTest, AddEmployee) {
    Employee emp = create_employee(1, "John", 160.5);
    db->add_employee(emp);
    EXPECT_EQ(db->size(), 1);
}

TEST_F(ThreadSafeEmployeesTest, ReadEmployee) {
    Employee emp = create_employee(42, "Alice", 120.0);
    db->add_employee(emp);

    Employee result;
    bool found = db->read_employee(42, result);

    EXPECT_TRUE(found);
    EXPECT_EQ(result.num, 42);
    EXPECT_STREQ(result.name, "Alice");
    EXPECT_DOUBLE_EQ(result.hours, 120.0);
}

TEST_F(ThreadSafeEmployeesTest, UpdateEmployee) {
    Employee emp = create_employee(1, "OldName", 100.0);
    db->add_employee(emp);

    Employee updated = create_employee(1, "NewName", 200.0);
    bool success = db->update_employee(1, updated);

    EXPECT_TRUE(success);

    Employee result;
    db->read_employee(1, result);
    EXPECT_STREQ(result.name, "NewName");
    EXPECT_DOUBLE_EQ(result.hours, 200.0);
}

TEST_F(ThreadSafeEmployeesTest, DeleteEmployee) {
    Employee emp = create_employee(1, "ToDelete", 100.0);
    db->add_employee(emp);

    bool deleted = db->delete_employee(1);
    EXPECT_TRUE(deleted);
    EXPECT_EQ(db->size(), 0);
}

// Многопоточные тесты
TEST_F(ThreadSafeEmployeesTest, ConcurrentReads) {
    Employee emp = create_employee(1, "Shared", 150.0);
    db->add_employee(emp);

    const int num_threads = 50;
    std::vector<std::thread> readers;
    std::atomic<int> success_count{ 0 };

    for (int i = 0; i < num_threads; ++i) {
        readers.emplace_back([&]() {
            Employee result;
            if (db->read_employee(1, result)) {
                success_count++;
            }
            });
    }

    for (auto& t : readers) t.join();
    EXPECT_EQ(success_count.load(), num_threads);
}

TEST_F(ThreadSafeEmployeesTest, GetAllEmployees) {
    for (int i = 1; i <= 5; ++i) {
        Employee emp = create_employee(i, ("Emp" + std::to_string(i)).c_str(), i * 20.0);
        db->add_employee(emp);
    }

    std::vector<Employee> actual = db->get_all();
    EXPECT_EQ(actual.size(), 5);
}

TEST_F(ThreadSafeEmployeesTest, ClearDatabase) {
    for (int i = 1; i <= 3; ++i) {
        Employee emp = create_employee(i, "Test", 100.0);
        db->add_employee(emp);
    }

    EXPECT_EQ(db->size(), 3);
    db->clear();
    EXPECT_EQ(db->size(), 0);
}