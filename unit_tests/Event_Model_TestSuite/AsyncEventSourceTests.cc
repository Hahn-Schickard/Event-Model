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
using ::testing::Not;
using ::testing::Pointee;
using ::testing::Throw;

struct ExceptionHandlerInterface {
  virtual void handle(exception_ptr ex) = 0;
};

struct MockExceptionHandler : public ExceptionHandlerInterface {
  MOCK_METHOD(void, handle, (exception_ptr ex), (override final));
};

TEST(CallbackTest, canCall) {
  auto handler = make_shared<MockExceptionHandler>();
  EXPECT_CALL(*handler, handle(::testing::_)).Times(1);

  auto callback =
      bind(&ExceptionHandlerInterface::handle, handler, placeholders::_1);

  exception_ptr eptr;
  try {
    throw runtime_error("");
  } catch (const exception &e) {
    eptr = std::current_exception(); // capture
  }

  callback(eptr);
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

  bool empty() { return !hasListeners(); }
  size_t size() { return currentListenerCount(); }
};

class EventListenerMock : EventListenerInterface<PersonEvent> {
public:
  EventListenerMock(shared_ptr<Vestibule> event_source)
      : EventListenerInterface(event_source) {}

  MOCK_METHOD(void, handleEvent, (shared_ptr<PersonEvent>), (override));
};

class AsyncEventSourceTests : public ::testing::Test {
protected:
  void SetUp() override {
    try {
      exception_handler = make_shared<MockExceptionHandler>();
      vestibule = make_shared<Vestibule>(exception_handler);
    } catch (exception &ex) {
      cerr << "Caught an unhandled exception while initializing tests "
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
    FAIL() << "Caught an unhandled exception. Exception: " << ex.what() << endl;
  }
}

TEST_F(AsyncEventSourceTests, notifiesOnlyLivingListiner) {
  try {
    auto freiburg_booth = make_shared<EventListenerMock>(vestibule);
    auto pozdam_booth = make_shared<EventListenerMock>(vestibule);

    EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_))
        .WillOnce(
            [](shared_ptr<PersonEvent>) { this_thread::sleep_for(10ms); });
    EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_)).Times(0);
    EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(0);

    pozdam_booth.reset();
    vestibule->registerPerson("Steve");
    vestibule.reset();
  } catch (exception &ex) {
    FAIL() << "Caught an unhandled exception. Exception: " << ex.what() << endl;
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
    FAIL() << "Caught an unhandled exception. Exception: " << ex.what() << endl;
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
    FAIL() << "Caught an unhandled exception. Exception: " << ex.what() << endl;
  }
}

TEST_F(AsyncEventSourceTests, canHandleExceptions) {
  try {
    auto freiburg_booth = make_shared<EventListenerMock>(vestibule);
    auto pozdam_booth = make_shared<EventListenerMock>(vestibule);

    EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_))
        .Times(1)
        .WillOnce(Throw(runtime_error("Exception thrown from Freiburg.")));
    EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_))
        .WillOnce(Throw(runtime_error("Exception thrown from Pozdam.")));
    EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(2);

    vestibule->registerPerson("Steve");

    vestibule.reset();
  } catch (exception &ex) {
    FAIL() << "Caught an unhandled exception. Exception: " << ex.what() << endl;
  }
}

TEST_F(AsyncEventSourceTests, canHandleExceptionAndNormalEvent) {
  try {
    auto freiburg_booth = make_shared<EventListenerMock>(vestibule);
    auto pozdam_booth = make_shared<EventListenerMock>(vestibule);

    auto exception_event = PersonEvent("Steve", PersonEventType::REGISTERED);

    EXPECT_CALL(*freiburg_booth, handleEvent(Pointee(exception_event)))
        .Times(1)
        .WillOnce(Throw(runtime_error("Exception thrown from Freiburg.")));
    EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(1);
    EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_)).Times(2);
    EXPECT_CALL(*freiburg_booth, handleEvent(Not(Pointee(exception_event))))
        .Times(1);

    vestibule->registerPerson("Steve");
    vestibule->registerPerson("Dave");

    vestibule.reset();
  } catch (exception &ex) {
    FAIL() << "Caught an unhandled exception. Exception: " << ex.what() << endl;
  }
}

TEST_F(AsyncEventSourceTests, canGetSize) {
  EXPECT_TRUE(vestibule->empty());
  EXPECT_EQ(vestibule->size(), 0);

  auto freiburg_booth = make_shared<EventListenerMock>(vestibule);
  EXPECT_FALSE(vestibule->empty());
  EXPECT_EQ(vestibule->size(), 1);
  //@TODO: add multithread safety tests
}