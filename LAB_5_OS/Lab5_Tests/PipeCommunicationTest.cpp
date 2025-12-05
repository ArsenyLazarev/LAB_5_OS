#include "pch.h"
#include <gtest/gtest.h>
#include <windows.h>
#include <string>
#include <thread>

class PipeTest : public ::testing::Test {
protected:
    void SetUp() override {
        pipe_name = L"\\\\.\\pipe\\test_pipe_" + std::to_wstring(GetCurrentProcessId());
    }

    std::wstring pipe_name;
};

TEST_F(PipeTest, CreateAndClosePipe) {
    HANDLE hPipe = CreateNamedPipe(
        pipe_name.c_str(),
        PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
        1,  
        1024, 
        1024,  
        0,    
        NULL  
    );

    EXPECT_NE(hPipe, INVALID_HANDLE_VALUE)
        << "Failed to create named pipe. Error: " << GetLastError();

    if (hPipe != INVALID_HANDLE_VALUE) {
        BOOL success = CloseHandle(hPipe);
        EXPECT_TRUE(success) << "Failed to close pipe handle";
    }
}

TEST_F(PipeTest, SimpleClientServerCommunication) {
    // Запускаем серверный поток
    std::thread server_thread([this]() {
        HANDLE hPipe = CreateNamedPipe(
            pipe_name.c_str(),
            PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
            1, 1024, 1024, 0, NULL);

        ASSERT_NE(hPipe, INVALID_HANDLE_VALUE);

        // Ждем подключения
        BOOL connected = ConnectNamedPipe(hPipe, NULL);
        ASSERT_TRUE(connected || GetLastError() == ERROR_PIPE_CONNECTED);

        // Читаем сообщение
        char buffer[100];
        DWORD bytesRead;
        BOOL success = ReadFile(hPipe, buffer, sizeof(buffer), &bytesRead, NULL);
        ASSERT_TRUE(success);

        // Отправляем ответ
        const char* response = "Hello from server";
        DWORD bytesWritten;
        success = WriteFile(hPipe, response, (DWORD)strlen(response) + 1, &bytesWritten, NULL);
        ASSERT_TRUE(success);

        DisconnectNamedPipe(hPipe);
        CloseHandle(hPipe);
        });

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    HANDLE hPipe = CreateFile(
        pipe_name.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, 0, NULL);

    EXPECT_NE(hPipe, INVALID_HANDLE_VALUE);

    if (hPipe != INVALID_HANDLE_VALUE) {
        const char* message = "Hello from client";
        DWORD bytesWritten;
        BOOL success = WriteFile(hPipe, message, (DWORD)strlen(message) + 1, &bytesWritten, NULL);
        EXPECT_TRUE(success);

        char buffer[100];
        DWORD bytesRead;
        success = ReadFile(hPipe, buffer, sizeof(buffer), &bytesRead, NULL);
        EXPECT_TRUE(success);

        EXPECT_STREQ(buffer, "Hello from server");

        CloseHandle(hPipe);
    }

    server_thread.join();
}