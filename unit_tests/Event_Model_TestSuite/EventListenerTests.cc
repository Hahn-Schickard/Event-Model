#include "EventListenerInterface.hpp"
#include "EventModelTestsShared.hpp"
#include "EventSource.hpp"

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>

using namespace std;
using namespace Event_Model;

class RegistrationTable : public EventSource<PersonEvent> {
public:
  void registerPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::REGISTERED));
  }
  void deregisterPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::DEREGISTERED));
  }
};

class ConventionBoothMock {
public:
  MOCK_METHOD(void, handleEvent, (shared_ptr<PersonEvent>));
};

using Listener = EventListenerInterface<PersonEvent, size_t>;

class EventListenerTests : public ::testing::Test {
protected:
  void SetUp() override {
    table = make_shared<RegistrationTable>();
    booth = make_shared<ConventionBoothMock>();
    listener = make_shared<Listener>(table,
      [this](shared_ptr<PersonEvent> && e) {
        booth->handleEvent(e);
      });
  }

  shared_ptr<RegistrationTable> table;
  shared_ptr<ConventionBoothMock> booth;
  shared_ptr<Listener> listener;
};

MATCHER_P(EventPtrIsEqual, value, "") {
  if (arg->getName() == value->getName() &&
      arg->getEventType() == value->getEventType())
    return true;
  else
    return false;
}

TEST_F(EventListenerTests, canNotifyOnRegistration) {
  EXPECT_CALL(*booth, handleEvent(EventPtrIsEqual(make_shared<PersonEvent>(
                          "Bob", PersonEventType::REGISTERED))))
      .Times(1);

  table->registerPerson("Bob");
}

TEST_F(EventListenerTests, canNotifyOnDeRegistration) {
  EXPECT_CALL(*booth, handleEvent(EventPtrIsEqual(make_shared<PersonEvent>(
                          "Bob", PersonEventType::DEREGISTERED))))
      .Times(1);

  table->deregisterPerson("Bob");
}