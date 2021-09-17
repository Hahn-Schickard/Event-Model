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
  void handleException(std::exception_ptr ex) {
    if (ex) {
      std::rethrow_exception(ex);
    }
  }

public:
  RegistrationTable()
      : EventSource(bind(&RegistrationTable::handleException, this,
                         placeholders::_1)) {}

  void registerPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::REGISTERED));
  }
  void deregisterPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::DEREGISTERED));
  }
};

class ConventionBoothMock : public EventListenerInterface<PersonEvent> {
public:
  ConventionBoothMock(shared_ptr<RegistrationTable> table)
      : EventListenerInterface(table) {}

  MOCK_METHOD(void, handleEvent, (shared_ptr<PersonEvent>), (override));
};

class EventListenerTests : public ::testing::Test {
protected:
  void SetUp() override {
    table = make_shared<RegistrationTable>();
    booth = make_shared<ConventionBoothMock>(table);
  }

  shared_ptr<RegistrationTable> table;
  shared_ptr<ConventionBoothMock> booth;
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

TEST_F(EventListenerTests, throwsExceptionOnBaseEventCall) {
  auto base_listener = make_shared<EventListenerInterface<PersonEvent>>(table);

  EXPECT_THROW(table->registerPerson("Bob"),
               CalledBaseHandleEventImplementation);
}