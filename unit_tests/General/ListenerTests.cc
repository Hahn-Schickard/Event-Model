#include "ListenerBuilder.hpp"
#include "Source.hpp"
#include "ThreadPool.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <thread>

namespace Event_Model::tests {
using namespace std;
using namespace ::testing;

// NOLINTNEXTLINE(readability-identifier-naming)
MATCHER_P(ExceptionPointee, exception_type, "") {
  try {
    rethrow_exception(arg);
    return false;
  } catch (const exception& ex) {
    return typeid(ex) == typeid(exception_type);
  }
}

class ListenerTests : public Test {
protected:
  using EventHandlerCallable = function<void(const shared_ptr<int>&)>;

  ListenerTests() : source_(make_shared<Source<int>>()) {}

  int eventValue() { return ++last_value_; }

  shared_ptr<int> eventValuePointer() { return make_shared<int>(eventValue()); }

  SourceInterfacePtr<int> source_;

private:
  int last_value_ = {0};
};

TEST_F(ListenerTests, throwsSourceNotInstantiated) {

  EXPECT_THROW(
      {
        makeListener<int>(EventHandlerCallable(), ExceptionHandler(),
            SourceInterfacePtr<int>());
      },
      SourceNotInstantiated);
}

TEST_F(ListenerTests, throwsCallbackNotAvailable) {
  MockFunction<void(const exception_ptr&)> mock_exception_handler;

  EXPECT_CALL(
      mock_exception_handler, Call(ExceptionPointee(CallbackNotAvailable())))
      .Times(Exactly(1));

  EXPECT_NO_THROW({
    auto listener = makeListener<int>(EventHandlerCallable(),
        mock_exception_handler.AsStdFunction(), source_);
    source_->make_notify(eventValue());
  });
}

TEST_F(ListenerTests, canReceiveNotification) {
  MockFunction<void(const exception_ptr&)> mock_exception_handler;
  MockFunction<void(const shared_ptr<int>&)> mock_callable;
  auto event_value = eventValuePointer();

  EXPECT_CALL(mock_exception_handler, Call(_)).Times(Exactly(0));
  EXPECT_CALL(mock_callable, Call(event_value)).Times(Exactly(1));

  EXPECT_NO_THROW({
    auto listener = makeListener<int>(mock_callable.AsStdFunction(),
        mock_exception_handler.AsStdFunction(), source_);
    source_->notify(event_value);
  });
}

TEST_F(ListenerTests, canUnsubscribe) {
  MockFunction<void(const exception_ptr&)> mock_exception_handler;
  MockFunction<void(const shared_ptr<int>&)> mock_callable;
  auto event_value = eventValuePointer();

  EXPECT_CALL(mock_exception_handler, Call(_)).Times(Exactly(0));
  EXPECT_CALL(mock_callable, Call(_)).Times(Exactly(0));
  EXPECT_CALL(mock_callable, Call(event_value)).Times(Exactly(1));

  EXPECT_NO_THROW({
    auto listener = makeListener<int>(mock_callable.AsStdFunction(),
        mock_exception_handler.AsStdFunction(), source_);
    source_->notify(event_value);
    listener.reset();
    source_->make_notify(eventValue());
  });
}

TEST_F(ListenerTests, canHandleSharedException) {
  MockFunction<void(const exception_ptr&)> mock_exception_handler;
  MockFunction<void(const shared_ptr<int>&)> mock_callable;
  auto target_exception = logic_error("Test shared thrown exceptions");

  EXPECT_CALL(mock_exception_handler, Call(ExceptionPointee(target_exception)))
      .Times(Exactly(1));
  EXPECT_CALL(mock_callable, Call(_))
      .Times(Exactly(1))
      .WillOnce(Throw(target_exception));

  EXPECT_NO_THROW({
    auto listener = makeListener<int>(mock_callable.AsStdFunction(),
        mock_exception_handler.AsStdFunction(), source_);
    source_->make_notify(eventValue());
  });
}

TEST_F(ListenerTests, canHandleSharedExceptionBeforeEvent) {
  MockFunction<void(const exception_ptr&)> mock_exception_handler;
  MockFunction<void(const shared_ptr<int>&)> mock_callable;
  auto target_exception =
      logic_error("Test shared thrown exceptions before event was handled");
  // NOLINTNEXTLINE(readability-magic-numbers)
  auto exception_generator = eventValuePointer();
  auto event_value = eventValuePointer();

  EXPECT_CALL(mock_exception_handler, Call(ExceptionPointee(target_exception)))
      .Times(Exactly(1));
  EXPECT_CALL(mock_callable, Call(event_value)).Times(Exactly(1));
  EXPECT_CALL(mock_callable, Call(exception_generator))
      .Times(Exactly(1))
      .WillOnce(Throw(target_exception));

  EXPECT_NO_THROW({
    auto listener = makeListener<int>(mock_callable.AsStdFunction(),
        mock_exception_handler.AsStdFunction(), source_);
    source_->notify(exception_generator);
    this_thread::sleep_for(Simple_Thread_Pool::Manager::clearDuration());
    source_->notify(event_value);
  });
}

TEST_F(ListenerTests, canHandleSharedExceptionAfterEvent) {
  MockFunction<void(const exception_ptr&)> mock_exception_handler;
  MockFunction<void(const shared_ptr<int>&)> mock_callable;
  auto target_exception =
      logic_error("Test shared thrown exceptions after event was handled");
  auto event_value = eventValuePointer();

  EXPECT_CALL(mock_exception_handler, Call(ExceptionPointee(target_exception)))
      .Times(Exactly(1));
  EXPECT_CALL(mock_callable, Call(_))
      .Times(Exactly(1))
      .WillOnce(Throw(target_exception));
  EXPECT_CALL(mock_callable, Call(event_value)).Times(Exactly(1));

  EXPECT_NO_THROW({
    auto listener = makeListener<int>(mock_callable.AsStdFunction(),
        mock_exception_handler.AsStdFunction(), source_);
    source_->notify(event_value);
    this_thread::sleep_for(Simple_Thread_Pool::Manager::clearDuration());
    source_->make_notify(eventValue());
  });
}

TEST_F(ListenerTests, canHandleException) {
  MockFunction<void(const exception_ptr&)> mock_exception_handler_a;
  MockFunction<void(const exception_ptr&)> mock_exception_handler_b;
  MockFunction<void(const shared_ptr<int>&)> mock_callable_a;
  MockFunction<void(const shared_ptr<int>&)> mock_callable_b;
  auto a_target_exception = out_of_range("Exception thrown by callable A");
  auto b_target_exception = domain_error("Exception thrown by callable B");

  EXPECT_CALL(mock_exception_handler_a, Call(_)).Times(Exactly(0));
  EXPECT_CALL(
      mock_exception_handler_a, Call(ExceptionPointee(a_target_exception)))
      .Times(Exactly(1));

  EXPECT_CALL(mock_exception_handler_b, Call(_)).Times(Exactly(0));
  EXPECT_CALL(
      mock_exception_handler_b, Call(ExceptionPointee(b_target_exception)))
      .Times(Exactly(1));

  EXPECT_CALL(mock_callable_a, Call(_))
      .Times(Exactly(1))
      .WillOnce(Throw(a_target_exception));
  EXPECT_CALL(mock_callable_b, Call(_))
      .Times(Exactly(1))
      .WillOnce(Throw(b_target_exception));

  EXPECT_NO_THROW({
    auto listener_a = makeListener<int>(mock_callable_a.AsStdFunction(),
        mock_exception_handler_a.AsStdFunction(), source_);
    auto listener_b = makeListener<int>(mock_callable_b.AsStdFunction(),
        mock_exception_handler_b.AsStdFunction(), source_);
    source_->make_notify(eventValue());
  });
}
} // namespace Event_Model::tests
