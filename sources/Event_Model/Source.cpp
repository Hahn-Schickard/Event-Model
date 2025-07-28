#include "Source.hpp"

#include <sigslot/signal.hpp>

namespace Event_Model::details {
using namespace std;

/**
 * @brief Wrapped sigslot::connection to auto-manage connection lifetime with
 * ConnectionPtr
 *
 */
struct SigSlotConnection : public Connection {
  SigSlotConnection(
      TypeErasedCallbackPtr&& callback, sigslot::connection&& connection)
      // We need to own the TypeErasedSignalPtr, to ensure that it lives for the
      // entire lifetime of SigSlotConnection object, if we don't
      // TypeErasedSignalPtr will be destroyed once
      // SourceImplementation::subscribe() goes out of scope
      : callback_(move(callback)), connection_(move(connection)) {}

  ~SigSlotConnection() override {
    connection_.disconnect();
    callback_.reset();
  }

private:
  TypeErasedCallbackPtr callback_;
  sigslot::connection connection_;
};

/**
 * @brief Concrete implementation for DecoupledSource with sigslot::signal
 *
 */
struct SigSlotSource : public DecoupledSource {
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  using Dispatcher = sigslot::signal<>;
#else
  using Dispatcher = sigslot::signal_st<>;
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4

  ~SigSlotSource() override = default;

  ConnectionPtr subscribe(TypeErasedCallbackPtr&& callback) override {
    auto connection = signal_.connect(&TypeErasedCallback::call, callback);
    return make_shared<SigSlotConnection>(move(callback), move(connection));
  }

  void notify() override { signal_(); }

private:
  Dispatcher signal_;
};

DecoupledSourcePtr makeDecoupledSource() {
  return make_unique<SigSlotSource>();
}

}; // namespace Event_Model::details