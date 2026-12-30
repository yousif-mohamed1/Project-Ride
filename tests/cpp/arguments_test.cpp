// A file dropped on the program must never be taken for the picture to write.
#include "arguments.hpp"
#include "tests/cpp/check.hpp"

template <int count>
static const wchar_t* asked(const wchar_t* const (&words)[count]) {
  return pictureFile(count, words);
}

int main() {
  CHECK(!asked({L"ProjectRide.exe"}));
  CHECK(!asked({L"ProjectRide.exe", L"C:\\notes.txt"}));
  CHECK(!asked({L"ProjectRide.exe", L"C:\\notes.txt", L"C:\\more.txt"}));
  CHECK(!asked({L"ProjectRide.exe", L"--picture"}));
  const wchar_t* file = asked({L"ProjectRide.exe", L"--picture", L"out.png", L"speed=100"});
  CHECK(file && !std::wcscmp(file, L"out.png"));
  return done();
}
