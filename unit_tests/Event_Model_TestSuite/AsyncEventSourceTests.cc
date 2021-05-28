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

class EventListenerMock {
public:
  MOCK_METHOD(void, handleEvent, (shared_ptr<PersonEvent>));
};

using Listener = EventListenerInterface<PersonEvent,
  AsyncEventSource<PersonEvent>::Handle>;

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
    auto freiburg_booth = make_shared<EventListenerMock>();
    Listener listener(vestibule,
      [freiburg_booth](shared_ptr<PersonEvent> && e) {
        freiburg_booth->handleEvent(e);
      });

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
    auto freiburg_booth = make_shared<EventListenerMock>();
    Listener freiburg_listener(vestibule,
      [freiburg_booth](shared_ptr<PersonEvent> && e) {
        freiburg_booth->handleEvent(e);
      });
    auto pozdam_booth = make_shared<EventListenerMock>();
    Listener pozdam_listener(vestibule,
      [pozdam_booth](shared_ptr<PersonEvent> && e) {
        pozdam_booth->handleEvent(e);
      });

    EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_))
        .WillOnce(
            [](shared_ptr<PersonEvent>) { this_thread::sleep_for(10ms); });
    EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_)).Times(0);
    EXPECT_CALL(*exception_handler, handle(::testing::_)).Times(0);

    pozdam_booth.reset();
    vestibule->registerPerson("Steve");
    vestibule.reset();
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception. Exception: " << ex.what() << endl;
  }
}

TEST_F(AsyncEventSourceTests, canNotify2Listeners) {
  try {
    auto freiburg_booth = make_shared<EventListenerMock>();
    Listener freiburg_listener(vestibule,
      [freiburg_booth](shared_ptr<PersonEvent> && e) {
        freiburg_booth->handleEvent(e);
      });
    auto pozdam_booth = make_shared<EventListenerMock>();
    Listener pozdam_listener(vestibule,
      [pozdam_booth](shared_ptr<PersonEvent> && e) {
        pozdam_booth->handleEvent(e);
      });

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
    auto freiburg_booth = make_shared<EventListenerMock>();
    Listener freiburg_listener(vestibule,
      [freiburg_booth](shared_ptr<PersonEvent> && e) {
        freiburg_booth->handleEvent(e);
      });
    auto pozdam_booth = make_shared<EventListenerMock>();
    Listener pozdam_listener(vestibule,
      [pozdam_booth](shared_ptr<PersonEvent> && e) {
        pozdam_booth->handleEvent(e);
      });
    auto stutgart_booth = make_shared<EventListenerMock>();
    Listener stutgart_listener(vestibule,
      [stutgart_booth](shared_ptr<PersonEvent> && e) {
        stutgart_booth->handleEvent(e);
      });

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
    auto freiburg_booth = make_shared<EventListenerMock>();
    Listener freiburg_listener(vestibule,
      [freiburg_booth](shared_ptr<PersonEvent> && e) {
        freiburg_booth->handleEvent(e);
      });
    auto pozdam_booth = make_shared<EventListenerMock>();
    Listener pozdam_listener(vestibule,
      [pozdam_booth](shared_ptr<PersonEvent> && e) {
        pozdam_booth->handleEvent(e);
      });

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