#include "AsyncEventSource.hpp"
#include "EventModelTestsShared.hpp"

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <functional>
#include <iostream>
#include <memory>

using namespace std;
using namespace Event_Model;
using ::testing::Exactly;
using ::testing::Throw;

struct ExceptionHandlerInterface {
  virtual void handle(const exception &ex) = 0;
};

struct MockExceptionHandler : public ExceptionHandlerInterface {
  MOCK_METHOD(void, handle, (const exception &ex), (override final));
};

TEST(CallbackTest, canCall) {
  auto handler = make_shared<MockExceptionHandler>();
  EXPECT_CALL(*handler, handle(::testing::_)).Times(Exactly(1));

  auto callback =
      bind(&ExceptionHandlerInterface::handle, handler, placeholders::_1);

  callback(runtime_error(""));
}

class Vestibule : public AsyncEventSource<PersonEvent> {
public:
  Vestibule(shared_ptr<ExceptionHandlerInterface> handler)
      : AsyncEventSource(bind(&ExceptionHandlerInterface::handle, handler,
                              placeholders::_1)) {}

  void attach(EventListenerRawPtr<PersonEvent> listener) override {
    cout << "Attatching a listener at: " << listener << " address" << endl;
    AsyncEventSource::attach(listener);
  }

  void registerPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::REGISTERED));
  }
  void deregisterPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::DEREGISTERED));
  }
};

class Booth : public EventListener<PersonEvent> {
  string name_ = string();

public:
  Booth(shared_ptr<Vestibule> event_source, string name)
      : EventListener(event_source), name_(name) {}

  MOCK_METHOD(void, handleEvent, (shared_ptr<PersonEvent> event),
              (override final));

  void addDelay(chrono::microseconds delay = chrono::microseconds(10)) {
    ON_CALL(*this, handleEvent)
        .WillByDefault([this, delay](shared_ptr<PersonEvent> /*event*/) {
          this_thread::sleep_for(delay);
          cout << "Done sleeping!" << endl;
        });
  }
};

class AsyncEventSourceTests : public ::testing::Test {
protected:
  void SetUp() override {
    try {
      exception_handler = make_shared<MockExceptionHandler>();
      vestibule = make_shared<Vestibule>(exception_handler);
      freiburg_booth = make_shared<Booth>(vestibule, "Freiburg University");
      pozdam_booth = make_shared<Booth>(vestibule, "Pozdam University");
    } catch (exception &ex) {
      cerr << "Cought an unhandeled exception while initializing tests "
              "fixture. Exception: "
           << ex.what() << endl;
    }
  }

  shared_ptr<MockExceptionHandler> exception_handler;
  shared_ptr<Vestibule> vestibule;
  shared_ptr<Booth> freiburg_booth;
  shared_ptr<Booth> pozdam_booth;
};

TEST_F(AsyncEventSourceTests, canNotifyListeners) {
  EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_)).Times(1);
  EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_)).Times(1);
  EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(Exactly(0));
  freiburg_booth->addDelay();
  pozdam_booth->addDelay();

  try {
    vestibule->registerPerson("Steve");
    cout << "do I need to call somthing afterwards?" << endl;
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception from vestibule. Exception: "
           << ex.what() << endl;
  }
}

TEST_F(AsyncEventSourceTests, canHandleExceptionFromNotifer) {
  EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_)).Times(1);
  EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_))
      .WillOnce(Throw(runtime_error("Exception thrown from Pozdam.")));
  EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(Exactly(1));

  try {
    vestibule->registerPerson("Steve");
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception from vestibule. Exception: "
           << ex.what() << endl;
  }
}