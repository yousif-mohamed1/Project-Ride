// The log starts anew each time, keeps the one before, and a crash still gets its line.
#include "log.cpp"
#include "tests/cpp/check.hpp"

#include <process.h>

static std::string read(const wchar_t* name) {
  std::string all;
  if (FILE* in = _wfopen(name, L"r")) {
    char part[300];
    while (fgets(part, sizeof part, in)) all += part;
    fclose(in);
  }
  return all;
}

int main(int count, char** words) {
  const wchar_t *name = L"log_test.txt", *old = L"log_test.old.txt";
  if (count > 1) {  // started by the test below, to crash
    SetErrorMode(SEM_NOGPFAULTERRORBOX);
    openLog(name, old);
    logCrashes();
    *reinterpret_cast<volatile int*>(8) = 1;
    return 0;
  }
  DeleteFileW(name);
  DeleteFileW(old);
  logLine("nobody opened the log yet");
  CHECK(read(name).empty());

  openLog(name, old);
  logLine("first %d", 1);
  CHECK(read(name).find("first 1\n") != std::string::npos);
  fclose(file);
  openLog(name, old);
  logLine("second");
  logWindows();
  CHECK(read(name).find("first") == std::string::npos);
  CHECK(read(name).find("Windows 10.") != std::string::npos);
  CHECK(read(old).find("first 1\n") != std::string::npos);
  fclose(file);

  CHECK(_spawnl(_P_WAIT, words[0], "log_test", "crash", nullptr) != 0);
  const std::string crash = read(name);
  std::printf("%s", crash.c_str());
  CHECK(crash.find("Crash: error 0xC0000005 in log_test.exe at 0x") != std::string::npos);
  DeleteFileW(name);
  DeleteFileW(old);
  return done();
}
