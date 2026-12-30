// The menu draws 30 pictures a second at most. The ride itself never waits.
#include "pace.hpp"
#include "tests/cpp/check.hpp"

int main() {
  CHECK(restBefore(false, 0) == 0);
  CHECK(restBefore(true, 0) > 0.033 && restBefore(true, 0) < 0.034);
  CHECK(restBefore(true, 0.02) > 0.013 && restBefore(true, 0.02) < 0.014);
  CHECK(restBefore(true, 0.05) == 0);
  return done();
}
