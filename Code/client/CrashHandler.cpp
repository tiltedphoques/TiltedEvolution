#include <BranchInfo.h>
#include "CrashHandler.h"
#include <DbgHelp.h>
#include <Windows.h>
#include <chrono>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <strsafe.h>

using time_point = std::chrono::system_clock::time_point;

std::string SerializeTimePoint(const time_point& time, const std::string& format)
{
    std::time_t tt = std::chrono::system_clock::to_time_t(time);
    std::tm tm = *std::gmtime(&tt); // GMT (UTC)
    // std::tm tm = *std::localtime(&tt); //Locale time-zone, usually UTC by default.
    std::stringstream ss;
    ss << std::put_time(&tm, format.c_str());
    return ss.str();
}

LONG WINAPI VectoredExceptionHandler(PEXCEPTION_POINTERS pExceptionInfo)
{
    static int alreadyCrashed = 0;
    auto retval = EXCEPTION_CONTINUE_SEARCH;

    // Serialize 
    static std::mutex singleThreaded;
    std::unique_lock lock{singleThreaded};

    // Check for severe, not continuable and not software-originated exception
    if (pExceptionInfo->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION &&
        alreadyCrashed++ == 0)
    {
        spdlog::critical (__FUNCTION__ ": crash occurred!"); 
        
        spdlog::error(__FUNCTION__ ": exception code is {:x}, at address {}, flags {:x} ",
                      pExceptionInfo->ExceptionRecord->ExceptionCode,
                      pExceptionInfo->ExceptionRecord->ExceptionAddress,
                      pExceptionInfo->ExceptionRecord->ExceptionFlags);

#if (IS_MASTER)
        volatile static bool bMiniDump = false;
#else
        volatile static bool bMiniDump = true;
#endif
        if (bMiniDump)
        {
            try
            {
                wchar_t dumpPath[MAX_PATH];
                const DWORD cPathLength = GetModuleFileNameW(nullptr, dumpPath, MAX_PATH);
                if (cPathLength == 0 || cPathLength >= MAX_PATH)
                {
                    spdlog::error(__FUNCTION__ ": unable to locate the dump directory.");
                }
                else
                {
                    const DWORD cProcessId = GetCurrentProcessId();
                    std::ostringstream name;
                    name << "crash_" << SerializeTimePoint(std::chrono::system_clock::now(), "UTC_%Y-%m-%d_%H-%M-%S")
                         << '_' << cProcessId << ".dmp";

                    const auto cDumpPath = std::filesystem::path(dumpPath).parent_path() / name.str();
                    const HANDLE cDumpFile = CreateFileW(cDumpPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                                         FILE_ATTRIBUTE_NORMAL, nullptr);
                    if (cDumpFile == INVALID_HANDLE_VALUE)
                    {
                        const DWORD cError = GetLastError();
                        spdlog::error(__FUNCTION__ ": CreateFileW failed ({:#x}).", cError);
                    }
                    else
                    {
                        MINIDUMP_EXCEPTION_INFORMATION exceptionInfo{GetCurrentThreadId(), pExceptionInfo, FALSE};
                        const auto cDumpType = static_cast<MINIDUMP_TYPE>(
                            MiniDumpWithDataSegs | MiniDumpWithProcessThreadData | MiniDumpWithHandleData | MiniDumpWithThreadInfo);
                        const BOOL cWritten = MiniDumpWriteDump(GetCurrentProcess(), cProcessId, cDumpFile, cDumpType,
                                                               &exceptionInfo, nullptr, nullptr);
                        const DWORD cError = cWritten ? ERROR_SUCCESS : GetLastError();
                        CloseHandle(cDumpFile);
                        if (cWritten)
                        {
                            spdlog::critical(__FUNCTION__ ": coredump created -> flush logs.");
                            CrashHandler::RemovePreviousDump(cDumpPath);
                        }
                        else
                        {
                            DeleteFileW(cDumpPath.c_str());
                            spdlog::error(__FUNCTION__ ": MiniDumpWriteDump failed ({:#x}).", cError);
                        }
                    }
                }
            }
            catch (...) // Mini-dump is best effort only.
            {
                spdlog::error(__FUNCTION__ ": exception while handling the minidump.");
            }
        }

        // Something in STR breaks top-level unhandled exception filters.
        // The Win API for them is pretty clunky (non-atomic, not chainable), 
        // but they can do some important things. If someone actually set one
        // they probably meant it; make sure it actually runs.
        // This will make more CrashLogger mods work with STR.

        // Get the current unhandled exception filter. If it has changed
        // from when STR started up, invoke it here.
        LPTOP_LEVEL_EXCEPTION_FILTER pCurrentUnhandledExceptionFilter = SetUnhandledExceptionFilter(CrashHandler::GetOriginalUnhandledExceptionFilter());
        SetUnhandledExceptionFilter(pCurrentUnhandledExceptionFilter);
        if (pCurrentUnhandledExceptionFilter &&
            pCurrentUnhandledExceptionFilter != CrashHandler::GetOriginalUnhandledExceptionFilter())
        {
            spdlog::critical(__FUNCTION__ ": UnhandledExceptionFilter() workaround triggered.");

            lock.unlock(); // The external filter can reenter this handler.
            if ((*pCurrentUnhandledExceptionFilter)(pExceptionInfo) == EXCEPTION_CONTINUE_EXECUTION)
                retval = EXCEPTION_CONTINUE_EXECUTION;
            lock.lock();
        }

        spdlog::shutdown();
    }
    return retval;
}

LPTOP_LEVEL_EXCEPTION_FILTER CrashHandler::m_pUnhandled;
CrashHandler::CrashHandler()
{
    // Record the original (or as close as we can get) top-level unhandled exception handler.
    // We grab this so we can see if it is changed, presumably by a mod or even graphics drivers.
    // Something in STR breaks unhandled exception handling, so we'll fake it if necessary.
    // This is the only way to get the current setting, but the race is small.
    m_pUnhandled = SetUnhandledExceptionFilter(NULL);
    SetUnhandledExceptionFilter(m_pUnhandled);

    m_handler = AddVectoredExceptionHandler(1, &VectoredExceptionHandler);
}

CrashHandler::~CrashHandler()
{
}

void CrashHandler::RemovePreviousDump(const std::filesystem::path& acCurrentDump)
{
    std::error_code iterationError;
    auto it = std::filesystem::directory_iterator(acCurrentDump.parent_path(), iterationError);
    const std::filesystem::directory_iterator cEnd;
    for (; !iterationError && it != cEnd; it.increment(iterationError))
    {
        const auto& cPath = it->path();
        if (cPath == acCurrentDump || !cPath.filename().native().starts_with(L"crash_") || cPath.extension() != L".dmp")
            continue;

        std::error_code entryError;
        if (std::filesystem::is_regular_file(it->symlink_status(entryError)))
            DeleteFileW(cPath.c_str());
    }
}
