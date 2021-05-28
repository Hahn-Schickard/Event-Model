#include "EventListenerInterface.hpp"
#include "EventModelTestsShared.hpp"
#include "EventSource.hpp"

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <memory>

using namespace std;
using namespace Event_Model;

class RegistrationTableMock : public EventSource<PersonEvent> {
public:
  MOCK_METHOD(void, notify, (std::shared_ptr<PersonEvent>), (override));
};

class EventSourceTests : public ::testing::Test {
protected:
  void SetUp() override { table = make_shared<RegistrationTableMock>(); }

  shared_ptr<RegistrationTableMock> table;
};

class ConventionBooth {
public:
  void handleEvent(std::shared_ptr<PersonEvent>) {}
};

TEST(EventSourceExceptionTests, canDetachFromDeadBroadcaster) {
  auto non_existant_table = make_shared<RegistrationTableMock>();

  shared_ptr<ConventionBooth> booth;
  EXPECT_NO_THROW(booth = make_shared<ConventionBooth>());
  auto listener = make_shared<EventListenerInterface<PersonEvent,size_t>>(
    non_existant_table,
    [booth](shared_ptr<PersonEvent> && e) {
      booth->handleEvent(e);
    });

  non_existant_table.reset();
  EXPECT_NO_THROW(listener.reset());
}