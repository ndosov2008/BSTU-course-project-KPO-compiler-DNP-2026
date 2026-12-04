#include "pch.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <windows.h>

namespace
{
    constexpr size_t STR_BUF_SIZE = 256;
    constexpr size_t STR_MAX_LEN = STR_BUF_SIZE - 1;
    constexpr size_t NUM_BUF_SIZE = 32;
    constexpr size_t IN_NUM_BUF_SIZE = 64;
    constexpr UINT CP_WIN1251 = 1251;

    void ensureConsoleCP(UINT inputCP, UINT outputCP)
    {
        if (inputCP > 0 && GetConsoleCP() != inputCP)
            SetConsoleCP(inputCP);
        if (outputCP > 0 && GetConsoleOutputCP() != outputCP)
            SetConsoleOutputCP(outputCP);
    }

    void writeToConsole(const char* data, size_t len)
    {
        if (!data || len == 0) return;
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut == INVALID_HANDLE_VALUE || hOut == nullptr) return;

        DWORD written = 0;
        WriteConsoleA(hOut, data, static_cast<DWORD>(len), &written, nullptr);
    }

    size_t readLineFromConsole(char* buf, size_t bufSize)
    {
        if (!buf || bufSize == 0) return 0;
        buf[0] = '\0';

        HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
        if (hIn == INVALID_HANDLE_VALUE || hIn == nullptr) return 0;

        DWORD readCount = 0;
        if (!ReadConsoleA(hIn, buf, static_cast<DWORD>(bufSize - 1), &readCount, nullptr))
            return 0;

        buf[readCount] = '\0';
        while (readCount > 0 && (buf[readCount - 1] == '\r' || buf[readCount - 1] == '\n'))
        {
            buf[--readCount] = '\0';
        }
        return static_cast<size_t>(readCount);
    }
}

extern "C"
{
    void __stdcall outnum(int value)
    {
        ensureConsoleCP(0, CP_WIN1251);
        char buf[NUM_BUF_SIZE] = {};
        sprintf_s(buf, sizeof(buf), "%d", static_cast<short>(value));
        writeToConsole(buf, std::strlen(buf));
    }

    void __stdcall outchar(int value)
    {
        ensureConsoleCP(0, CP_WIN1251);
        char ch = static_cast<char>(value);
        writeToConsole(&ch, 1);
    }

    void __stdcall outstr(const char* ptr)
    {
        ensureConsoleCP(0, CP_WIN1251);
        if (!ptr) return;
        writeToConsole(ptr, std::strlen(ptr));
    }

    short __stdcall innum()
    {
        ensureConsoleCP(CP_WIN1251, 0);
        char buf[IN_NUM_BUF_SIZE] = {};
        if (readLineFromConsole(buf, sizeof(buf)) == 0)
            return 0;
        return static_cast<short>(std::atoi(buf));
    }

    char __stdcall inchar()
    {
        ensureConsoleCP(CP_WIN1251, 0);
        char buf[NUM_BUF_SIZE] = {};
        size_t len = readLineFromConsole(buf, sizeof(buf));
        for (size_t i = 0; i < len; ++i)
        {
            if (buf[i] != ' ' && buf[i] != '\t')
                return buf[i];
        }
        return '\0';
    }

    void __stdcall in_str(char* ptr)
    {
        ensureConsoleCP(CP_WIN1251, 0);
        if (!ptr) return;
        char buf[STR_BUF_SIZE] = {};
        readLineFromConsole(buf, sizeof(buf));
        strcpy_s(ptr, STR_BUF_SIZE, buf);
    }

    short __stdcall myabs(int value)
    {
        short v = static_cast<short>(value);
        return (v < 0) ? static_cast<short>(-v) : v;
    }

    short __stdcall mystrcmp(const char* s2, const char* s1)
    {
        const char* left = s1 ? s1 : "";
        const char* right = s2 ? s2 : "";
        int r = std::strcmp(left, right);
        if (r < 0) return -1;
        if (r > 0) return 1;
        return 0;
    }

    void __stdcall copystr(char* dst, const char* src)
    {
        if (!dst || !src) return;
        strncpy_s(dst, STR_BUF_SIZE, src, STR_MAX_LEN);
        dst[STR_MAX_LEN] = '\0';
    }
}