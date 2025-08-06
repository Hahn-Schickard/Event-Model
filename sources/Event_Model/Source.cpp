#include "Source.hpp"

#include <sigslot/signal.hpp>

namespace Event_Model::details {
using namespace std;

/**
 * @brief Wrapped sigslot::connection to auto-manage connection lifetime with
 * Event_Model::Connection
 *
 */
struct SigSlotConnection final : public Connection {
  explicit SigSlotConnection(sigslot::connection&& connection)
      : connection_(move(connection)) {}

  ~SigSlotConnection() override = default;
  SigSlotConnection(SigSlotConnection&&) = default;
  SigSlotConnection& operator=(SigSlotConnection&&) = default;

  SigSlotConnection(const SigSlotConnection&) = delete;
  SigSlotConnection& operator=(const SigSlotConnection&) = delete;

private:
  sigslot::scoped_connection connection_;
};

/**
 * @brief Concrete implementation for Event_Model::details::DecoupledSource
 * PImpl
 *
 */
struct SigSlotSource final : public DecoupledSource {
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  using Dispatcher = sigslot::signal<>;
#else
  using Dispatcher = sigslot::signal_st<>;
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4

  ~SigSlotSource() override = default;

  ConnectionPtr subscribe(TypeErasedCallbackPtr&& callback) override {
    auto connection =
        signal_.connect(&TypeErasedCallback::call, move(callback));
    return make_shared<SigSlotConnection>(move(connection));
  }

  void notify() override { signal_(); }

private:
  Dispatcher signal_;
};

DecoupledSourcePtr makeDecoupledSource() {
  return make_unique<SigSlotSource>();
}

}; // namespace Event_Model::details