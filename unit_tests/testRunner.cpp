#include "ThreadPool.hpp"

#include <gtest/gtest.h>

int main(int argc, char** argv) {
  Simple_Thread_Pool::Manager::initialise();
  testing::InitGoogleTest(&argc, argv);
  auto status = RUN_ALL_TESTS();
  Simple_Thread_Pool::Manager::terminate();
  return status;
}
