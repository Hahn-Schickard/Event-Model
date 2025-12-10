#include "ThreadPool.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <thread>

namespace Simple_Thread_Pool::tests {
using namespace std;
using namespace ::testing;

class ThreadPoolManagerTests : public Test {
protected:
  ThreadPoolManagerTests() { Manager::initialise(); }

  ~ThreadPoolManagerTests() override { Manager::terminate(); }
};

struct MockTypeErasedCallable : public TypeErasedCallable {
  MOCK_METHOD(void, call, (), (const, override));
};

TEST_F(ThreadPoolManagerTests, throwsExecutorNotInstantiated) {
  Manager::terminate();
  auto mock_callable = make_unique<MockTypeErasedCallable>();

  EXPECT_CALL(*mock_callable, call()).Times(Exactly(0));

  EXPECT_THROW(
      {
        // This block is supposed to throw
        // If we get a value, the test has failed
        // NOLINTNEXTLINE(bugprone-unused-local-non-trivial-variable)
        auto no_future = Manager::submitTask(move(mock_callable));
      },
      ExecutorNotInstantiated);
}

TEST_F(ThreadPoolManagerTests, throwsEmptyTaskCallable) {
  EXPECT_THROW(
      { // This block is supposed to throw
        // If we get a value, the test has failed
        // NOLINTNEXTLINE(bugprone-unused-local-non-trivial-variable)
        auto no_future = Manager::submitTask(TypeErasedCallablePtr());
      },
      EmptyTaskCallable);
}

TEST_F(ThreadPoolManagerTests, doubleTerminateDoesNothing) {
  EXPECT_NO_THROW({
    Manager::terminate();
    Manager::terminate();
  });
}

TEST_F(ThreadPoolManagerTests, canChangeClearDuration) {
  using namespace chrono;

  auto new_duration = 100ms;

  EXPECT_NE(Manager::clearDuration(), duration_cast<nanoseconds>(new_duration));
  Manager::initialise(new_duration);

  EXPECT_EQ(Manager::clearDuration(), duration_cast<nanoseconds>(new_duration));
}

TEST_F(ThreadPoolManagerTests, canSubmitAndClear) {
  auto mock_callable = make_unique<MockTypeErasedCallable>();

  EXPECT_CALL(*mock_callable, call()).Times(Exactly(1));

  EXPECT_NO_THROW({
    auto result = Manager::submitTask(move(mock_callable));
    result.get();
  });
}

TEST_F(ThreadPoolManagerTests, canSubmitAndGetException) {
  auto mock_callable = make_unique<MockTypeErasedCallable>();
  auto exception_msg = string("Testing thread pool task throwing an exception");

  EXPECT_CALL(*mock_callable, call())
      .Times(Exactly(1))
      .WillOnce(Throw(runtime_error(exception_msg)));

  EXPECT_THAT(
      [&mock_callable]() {
        auto result = Manager::submitTask(move(mock_callable));
        result.get();
      },
      Throws<runtime_error>(
          Property(&runtime_error::what, HasSubstr(exception_msg))));
}

TEST_F(ThreadPoolManagerTests, canClearTasksOutOfOrder) {
  auto slow_mock_callable = make_unique<MockTypeErasedCallable>();
  auto quick_mock_callable = make_unique<MockTypeErasedCallable>();

  EXPECT_CALL(*slow_mock_callable, call()).Times(Exactly(1)).WillOnce([]() {
    this_thread::sleep_for(1s);
  });
  EXPECT_CALL(*quick_mock_callable, call()).Times(Exactly(1)).WillOnce([]() {
    this_thread::sleep_for(100ms);
  });

  EXPECT_NO_THROW({
    auto slow_result = Manager::submitTask(move(slow_mock_callable));
    auto quick_result = Manager::submitTask(move(quick_mock_callable));

    if (slow_result.wait_for(100ms) == future_status::ready) {
      FAIL();
    }
    if (quick_result.wait_for(100ms) != future_status::ready) {
      FAIL();
    } else {
      quick_result.get();
    }
    slow_result.get();
  });
}

TEST_F(ThreadPoolManagerTests, canClearTasksAndExceptionsOutOfOrder) {
  auto slow_mock_callable = make_unique<MockTypeErasedCallable>();
  auto throwing_mock_callable = make_unique<MockTypeErasedCallable>();
  auto exception_msg = string("Testing thread pool task throwing an exception "
                              "while executing another task");

  EXPECT_CALL(*slow_mock_callable, call()).Times(Exactly(1)).WillOnce([]() {
    this_thread::sleep_for(1s);
  });
  EXPECT_CALL(*throwing_mock_callable, call())
      .Times(Exactly(1))
      .WillOnce([&exception_msg]() {
        this_thread::sleep_for(100ms);
        throw runtime_error(exception_msg);
      });

  EXPECT_NO_THROW({
    auto slow_result = Manager::submitTask(move(slow_mock_callable));
    auto throwing_result = Manager::submitTask(move(throwing_mock_callable));

    if (slow_result.wait_for(100ms) == future_status::ready) {
      FAIL();
    }
    if (throwing_result.wait_for(100ms) != future_status::ready) {
      FAIL();
    } else {
      EXPECT_THAT([&throwing_result]() { throwing_result.get(); },
          Throws<runtime_error>(
              Property(&runtime_error::what, HasSubstr(exception_msg))));
    }
    slow_result.get();
  });
}
} // namespace Simple_Thread_Pool::tests