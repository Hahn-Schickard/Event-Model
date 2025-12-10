#include "Source.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace Event_Model::tests {
using namespace std;
using namespace ::testing;

class SourceTests : public Test {
protected:
  SourceTests() : source_(make_shared<Source<int>>()) {}

  SourceInterfacePtr<int> source_;
};

TEST_F(SourceTests, throwsEmptyCallback) {
  using IntEventCallback = function<void(const shared_ptr<int>&)>;

  EXPECT_THROW(
      { auto connection = source_->subscribe(IntEventCallback()); },
      EmptyCallback);
}

TEST_F(SourceTests, throwsEmptyEventValue) {
  EXPECT_THROW({ source_->notify(shared_ptr<int>()); }, EmptyEventValue);
}

TEST_F(SourceTests, canSubscribe) {
  auto event_value = make_shared<int>(1);
  MockFunction<void(const shared_ptr<int>&)> mock_callable;

  EXPECT_CALL(mock_callable, Call(event_value)).Times(Exactly(1));

  EXPECT_NO_THROW({
    auto connection = source_->subscribe(mock_callable.AsStdFunction());
    source_->notify(event_value);
  });
}

TEST_F(SourceTests, canNotify) {
  EXPECT_NO_THROW({ source_->notify(make_shared<int>(1)); });
}

TEST_F(SourceTests, canMakeNotify) {
  EXPECT_NO_THROW({ source_->make_notify(2); });
}

TEST_F(SourceTests, canCallCallbacks) {
  MockFunction<void()> on_first_connect;
  MockFunction<void()> on_last_disconnect;
  MockFunction<void(const shared_ptr<int>&)> mock_callable;

  EXPECT_CALL(on_first_connect, Call()).Times(Exactly(1));
  EXPECT_CALL(on_last_disconnect, Call()).Times(Exactly(1));
  EXPECT_CALL(mock_callable, Call(_)).Times(Exactly(0));

  source_ = make_shared<Source<int>>(
      on_first_connect.AsStdFunction(), on_last_disconnect.AsStdFunction());
  auto connection = source_->subscribe(mock_callable.AsStdFunction());
  connection.reset();
  EXPECT_NO_THROW({ source_->make_notify(2); }); // ensure no one is notified
}

TEST_F(SourceTests, canDieBeforeListener) {
  MockFunction<void(const shared_ptr<int>&)> mock_callable;

  EXPECT_CALL(mock_callable, Call(_)).Times(Exactly(0));

  EXPECT_NO_THROW({
    auto connection = source_->subscribe(mock_callable.AsStdFunction());
    source_.reset();
    EXPECT_NE(connection, nullptr);
  });
}
} // namespace Event_Model::tests