#ifdef __TESTING_EVENT_MODEL_MULTITHREADED_CAPABILITIES_A0DC
#include "ThreadPool.hpp"
#endif //__TESTING_EVENT_MODEL_MULTITHREADED_CAPABILITIES_A0DC

#include <gtest/gtest.h>
#include <iostream>

using namespace std;

int main(int argc, char** argv) {
#ifdef __TESTING_EVENT_MODEL_MULTITHREADED_CAPABILITIES_A0DC
  cout << "Setting up the thread pool" << endl;
  Simple_Thread_Pool::Manager::initialise();
#endif //__TESTING_EVENT_MODEL_MULTITHREADED_CAPABILITIES_A0DC

  cout << "Setting up the GTest Framework" << endl;
  testing::InitGoogleTest(&argc, argv);

  cout << "Running tests" << endl;
  auto status = RUN_ALL_TESTS();
  cout << "Tests finished, result: " << status << endl;

#ifdef __TESTING_EVENT_MODEL_MULTITHREADED_CAPABILITIES_A0DC
  Simple_Thread_Pool::Manager::terminate();
  cout << "Thread poll cleaned up. Existing" << endl;
#endif //__TESTING_EVENT_MODEL_MULTITHREADED_CAPABILITIES_A0DC

  return status;
}
