#include "AsyncEventSource.hpp"
#include "EventListenerInterface.hpp"
#include "EventModelTestsShared.hpp"

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <iostream>
#include <memory>

using namespace std;
using namespace Event_Model;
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
      freiburg_booth = make_shared<EventListenerMock>(vestibule);
      pozdam_booth = make_shared<EventListenerMock>(vestibule);
    } catch (exception &ex) {
      cerr << "Cought an unhandeled exception while initializing tests "
              "fixture. Exception: "
           << ex.what() << endl;
    }
  }

  shared_ptr<MockExceptionHandler> exception_handler;
  shared_ptr<Vestibule> vestibule;
  shared_ptr<EventListenerMock> freiburg_booth;
  shared_ptr<EventListenerMock> pozdam_booth;
};

TEST_F(AsyncEventSourceTests, canNotifyListeners) {
  EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_)).Times(1);
  EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_)).Times(1);
  EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(0);

  try {
    vestibule->registerPerson("Steve");
    vestibule.reset();
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception from vestibule. Exception: "
           << ex.what() << endl;
  }
}

TEST_F(AsyncEventSourceTests, canHandleExceptionFromNotifer) {
  EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_)).Times(1);
  EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_))
      .WillOnce(Throw(runtime_error("Exception thrown from Pozdam.")));
  EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(1);

  try {
    vestibule->registerPerson("Steve");
    vestibule.reset();
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception from vestibule. Exception: "
           << ex.what() << endl;
  }
}