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
  // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
  void handleException(const std::exception_ptr& ex) {
    if (ex) {
      std::rethrow_exception(ex);
    }
  }

public:
  RegistrationTable()
      : EventSource(std::bind(
            &RegistrationTable::handleException, this, placeholders::_1)) {}

  void registerPerson(const string& name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::REGISTERED));
  }
  void deregisterPerson(const string& name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::DEREGISTERED));
  }
};

class ConventionBoothMock : public EventListenerInterface<PersonEvent> {
public:
  ConventionBoothMock(const shared_ptr<RegistrationTable>& table)
      : EventListenerInterface(table) {}

  MOCK_METHOD(void, handleEvent, (shared_ptr<PersonEvent>), (override));
};

class EventListenerTests : public ::testing::Test {
protected:
  void SetUp() override {
    table_ = make_shared<RegistrationTable>();
    booth_ = make_shared<ConventionBoothMock>(table_);
  }

  shared_ptr<RegistrationTable> table_;
  shared_ptr<ConventionBoothMock> booth_;
};

MATCHER_P(EventPtrIsEqual, value,
    "Check if given Event Ptr Values name and type are equal") {
  return (arg->getName() == value->getName() &&
      arg->getEventType() == value->getEventType());
}

// NOLINTNEXTLINE
TEST_F(EventListenerTests, canNotifyOnRegistration) {
  EXPECT_CALL(*booth_,
      handleEvent(EventPtrIsEqual(
          make_shared<PersonEvent>("Bob", PersonEventType::REGISTERED))))
      .Times(1);

  table_->registerPerson("Bob");
}

// NOLINTNEXTLINE
TEST_F(EventListenerTests, canNotifyOnDeRegistration) {
  EXPECT_CALL(*booth_,
      handleEvent(EventPtrIsEqual(
          make_shared<PersonEvent>("Bob", PersonEventType::DEREGISTERED))))
      .Times(1);

  table_->deregisterPerson("Bob");
}

// NOLINTNEXTLINE
TEST_F(EventListenerTests, throwsExceptionOnBaseEventCall) {
  auto base_listener = make_shared<EventListenerInterface<PersonEvent>>(table_);

  EXPECT_THROW(
      table_->registerPerson("Bob"), CalledBaseHandleEventImplementation);
}
