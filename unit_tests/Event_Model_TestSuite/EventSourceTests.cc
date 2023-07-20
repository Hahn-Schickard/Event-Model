#include "EventListenerInterface.hpp"
#include "EventModelTestsShared.hpp"
#include "EventSource.hpp"

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <memory>

using namespace std;
using namespace Event_Model;

class RegistrationTableMock : public EventSource<PersonEvent> {
  // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
  void handleException(const std::exception_ptr& ex) {
    if (ex) {
      std::rethrow_exception(ex);
    }
  }

public:
  RegistrationTableMock()
      : EventSource(std::bind(
            &RegistrationTableMock::handleException, this, placeholders::_1)) {}
  MOCK_METHOD(void, notify, (std::shared_ptr<PersonEvent>), (override));
};

class EventSourceTests : public ::testing::Test {
protected:
  void SetUp() override { table_ = make_shared<RegistrationTableMock>(); }

  shared_ptr<RegistrationTableMock> table_;
};

class ConventionBooth : public EventListenerInterface<PersonEvent> {
public:
  ConventionBooth(const shared_ptr<RegistrationTableMock>& table)
      : EventListenerInterface(table) {}

  void handleEvent(std::shared_ptr<PersonEvent>) override {}
};

// NOLINTNEXTLINE
TEST(EventSourceExceptionTests, canThrowInvalidArgument) {
  auto non_existant_table = shared_ptr<RegistrationTableMock>();

  EXPECT_THROW(make_shared<ConventionBooth>(non_existant_table),
      EventSourceIsNotInstantiated);
}

// NOLINTNEXTLINE
TEST(EventSourceExceptionTests, canDetachFromDeadBroadcaster) {
  auto non_existant_table = make_shared<RegistrationTableMock>();

  shared_ptr<ConventionBooth> booth;
  EXPECT_NO_THROW(booth = make_shared<ConventionBooth>(non_existant_table));

  non_existant_table.reset();
  EXPECT_NO_THROW(booth.reset());
}
