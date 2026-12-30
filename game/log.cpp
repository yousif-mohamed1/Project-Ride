#include "log.hpp"

#include <windows.h>
#include <shlobj.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>

static FILE* file = nullptr;

std::wstring logFolder() {
  wchar_t folder[MAX_PATH] = {};
  if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, folder))) return L"";
  const std::wstring mine = std::wstring(folder) + L"\\Project Ride";
  CreateDirectoryW(mine.c_str(), nullptr);
  return mine;
}

void openLog(const std::wstring& name, const std::wstring& old) {
  if (!old.empty()) MoveFileExW(name.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING);
  file = _wfopen(name.c_str(), L"w");
}

void logLine(const char* format, ...) {
  if (!file) return;
  char text[500];
  va_list values;
  va_start(values, format);
  vsnprintf(text, sizeof text, format, values);
  va_end(values);
  SYSTEMTIME now;
  GetLocalTime(&now);
  fprintf(file, "%02d:%02d:%02d %s\n", now.wHour, now.wMinute, now.wSecond, text);
  fflush(file);  // after a crash it is too late
}

void logWindows() {
  // GetVersionEx gives old numbers to programs that do not name every new Windows. This one tells the truth.
  using Ask = LONG(WINAPI*)(OSVERSIONINFOW*);
  const auto ask =
      reinterpret_cast<Ask>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion")));
  OSVERSIONINFOW about = {};
  about.dwOSVersionInfoSize = sizeof about;
  if (ask && ask(&about) == 0)
    logLine("Windows %lu.%lu.%lu", about.dwMajorVersion, about.dwMinorVersion, about.dwBuildNumber);
}

// Which file the code at this address came from, and how far into it: that stays the same at every start.
static LONG WINAPI onCrash(EXCEPTION_POINTERS* what) {
  const EXCEPTION_RECORD& e = *what->ExceptionRecord;
  HMODULE part = nullptr;
  char path[MAX_PATH] = "?";
  if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         static_cast<const char*>(e.ExceptionAddress), &part))
    GetModuleFileNameA(part, path, sizeof path);
  const char* last = strrchr(path, '\\');
  logLine("Crash: error 0x%08lX in %s at 0x%llX", e.ExceptionCode, last ? last + 1 : path,
          static_cast<unsigned long long>(static_cast<char*>(e.ExceptionAddress) - reinterpret_cast<char*>(part)));
  return EXCEPTION_CONTINUE_SEARCH;  // Windows closes the game as usual
}

void logCrashes() {
  SetUnhandledExceptionFilter(onCrash);
  std::set_terminate([] {
    logLine("Crash: an error in the program that nobody handled");
    abort();
  });
}
