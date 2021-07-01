#include "LoggerRepository.hpp"
#include "gtest/gtest.h"

int main(int argc, char **argv) {
  auto config = HaSLL::Configuration(
      "./log", "tests.log", "[%Y-%m-%d-%H:%M:%S:%F %z][%n]%^[%l]: %v%$",
      HaSLL::SeverityLevel::DEBUG, false, 8192, 2, 25, 100, 1);
  HaSLL::LoggerRepository::initialise(config);

  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
