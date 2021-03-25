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

struct Vestibule : AsyncEventSource<PersonEvent> {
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
      vestibule = make_shared<Vestibule>();
      freiburg_booth = make_shared<EventListenerMock>(vestibule);
      pozdam_booth = make_shared<EventListenerMock>(vestibule);
    } catch (exception &ex) {
      cerr << "Cought an unhandeled exception while initializing tests "
              "fixture. Exception: "
           << ex.what() << endl;
    }
  }

  shared_ptr<Vestibule> vestibule;
  shared_ptr<EventListenerMock> freiburg_booth;
  shared_ptr<EventListenerMock> pozdam_booth;
};

TEST_F(AsyncEventSourceTests, canNotifyListeners) {
  EXPECT_CALL(*freiburg_booth, handleEvent(::testing::_)).Times(1);
  EXPECT_CALL(*pozdam_booth, handleEvent(::testing::_)).Times(1);

  try {
    vestibule->registerPerson("Steve");
    this_thread::sleep_for(
        1ms); // can not exit scope before events are handeled;
  } catch (exception &ex) {
    FAIL() << "Cought unhandeled exception from vestibule. Exception: "
           << ex.what() << endl;
  }
}
