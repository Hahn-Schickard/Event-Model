#include "AsyncEventSource.hpp"
#include "EventListenerInterface.hpp"
#include "EventModelTestsShared.hpp"

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <condition_variable>
#include <memory>
#include <mutex>

using namespace std;
using namespace Event_Model;
using ::testing::DoDefault;
using ::testing::Throw;

struct ExceptionHandlerInterface {
  virtual void handle(const exception &ex) = 0;
};

struct MockExceptionHandler : public ExceptionHandlerInterface {
  MOCK_METHOD(void, handle, (const exception &ex), (override final));
};

TEST(CallbackTest, canCall) {
  auto handler = make_shared<MockExceptionHandler>();
  EXPECT_CALL(*handler, handle(::testing::_)).Times(1);

  auto callback =
      bind(&ExceptionHandlerInterface::handle, handler, placeholders::_1);

  callback(runtime_error(""));
}

struct Vestibule : AsyncEventSource<PersonEvent> {
  Vestibule(shared_ptr<ExceptionHandlerInterface> handler)
      : AsyncEventSource(bind(&ExceptionHandlerInterface::handle, handler,
                              placeholders::_1)) {}

  void registerPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::REGISTERED));
  }
  void deregisterPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::DEREGISTERED));
  }
};

class EventListenerMock : EventListenerInterface<PersonEvent> {
  bool cleared_;
  mutex clear_mutex_;
  condition_variable clear_condition_;

public:
  EventListenerMock(shared_ptr<Vestibule> event_source, bool wait_clear = true)
      : EventListenerInterface(event_source), cleared_(!wait_clear) {
    if (wait_clear) {
      ON_CALL(*this, handleEvent)
          .WillByDefault([this](shared_ptr<PersonEvent> /*event*/) {
            unique_lock event_lock(clear_mutex_);
            cleared_ = true;
            clear_condition_.notify_all();
          });
    }
  }

  ~EventListenerMock() {
    unique_lock dtor_lock(clear_mutex_);
    clear_condition_.wait(dtor_lock, [this]() { return cleared_; });
  }

  MOCK_METHOD(void, handleEvent, (shared_ptr<PersonEvent>), (override));
};

class AsyncEventSourceTests : public ::testing::Test {
protected:
  void SetUp() override {
    try {
      exception_handler = make_shared<MockExceptionHandler>();
      vestibule = make_shared<Vestibule>(exception_handler);
    } catch (exception &ex) {
      cerr << "Cought an unhandeled exception while initializing tests "
              "fixture. Exception: "
           << ex.what() << endl;
    }
  }

  shared_ptr<MockExceptionHandler> exception_handler;
  shared_ptr<Vestibule> vestibule;
};

TEST_F(AsyncEventSourceTests, canNotifyAListener) {
  try {
    auto freiburg_booth = make_shared<EventListenerMock>(vestibule);

    EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_)).Times(1);
    EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(0);

    vestibule->registerPerson("Steve");
    vestibule.reset();
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception. Exception: " << ex.what() << endl;
  }
}

TEST_F(AsyncEventSourceTests, notifiesOnlyLivingListiner) {
  try {
    auto freiburg_booth = make_shared<EventListenerMock>(vestibule);
    auto pozdam_booth = make_shared<EventListenerMock>(vestibule, false);

    EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_)).Times(1);
    EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_)).Times(0);
    EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(0);

    pozdam_booth.reset();
    vestibule->registerPerson("Steve");
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception. Exception: " << ex.what() << endl;
  }
}

TEST_F(AsyncEventSourceTests, canNotify2Listeners) {
  try {
    auto freiburg_booth = make_shared<EventListenerMock>(vestibule);
    auto pozdam_booth = make_shared<EventListenerMock>(vestibule);

    EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_)).Times(1);
    EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_)).Times(1);
    EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(0);

    vestibule->registerPerson("Steve");
    vestibule.reset();
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception. Exception: " << ex.what() << endl;
  }
}

TEST_F(AsyncEventSourceTests, canNotify3Listeners) {
  try {
    auto freiburg_booth = make_shared<EventListenerMock>(vestibule);
    auto pozdam_booth = make_shared<EventListenerMock>(vestibule);
    auto stutgart_booth = make_shared<EventListenerMock>(vestibule);

    EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_)).Times(1);
    EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_)).Times(1);
    EXPECT_CALL(*stutgart_booth, handleEvent(::testing::_)).Times(1);
    EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(0);

    vestibule->registerPerson("Steve");
    vestibule.reset();
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception. Exception: " << ex.what() << endl;
  }
}

MATCHER_P(ExceptionEq, comparison,
          "Checks if exception type and what() output is equal") {
  bool result = false;
  if (typeid(comparison) == typeid(exception)) {
    if (typeid(arg) == typeid(comparison)) {
      try {
        if (strcmp(arg.what(), comparison.what()) == 0) {
          result = true;
        }
      } catch (exception &ex) {
        // supress exception
      }
    }
  }
  return result;
}

TEST_F(AsyncEventSourceTests, canHandleExceptionFrom2Of2Listeners) {
  try {
    auto freiburg_booth = make_shared<EventListenerMock>(vestibule);
    auto pozdam_booth = make_shared<EventListenerMock>(vestibule);

    EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_))
        .WillOnce(Throw(runtime_error("Exception thrown from Freiburg.")))
        .WillRepeatedly(DoDefault());
    EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_))
        .WillOnce(Throw(runtime_error("Exception thrown from Pozdam.")))
        .WillRepeatedly(DoDefault());
    EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(2);

    vestibule->registerPerson("Steve");
    vestibule->deregisterPerson("Steve");
    vestibule->registerPerson("Dave");
    vestibule->deregisterPerson("Dave");
    vestibule.reset();
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception. Exception: " << ex.what() << endl;
  }
}