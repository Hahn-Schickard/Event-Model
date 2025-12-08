#include "Source.hpp"

#include <sigslot/signal.hpp>

namespace Event_Model::details {
using namespace std;

using OnDisconnect = function<void()>;

/**
 * @brief Wrapped sigslot::connection to auto-manage connection lifetime with
 * Event_Model::Connection
 *
 */
struct SigSlotConnection final : public Connection {
  explicit SigSlotConnection(sigslot::connection&& connection,
      const weak_ptr<OnDisconnect>& on_disconnect_cb)
      : connection_(move(connection)), on_disconnect_cb_(on_disconnect_cb) {}

  ~SigSlotConnection() override {
    if (auto on_disconnect = on_disconnect_cb_.lock()) {
      (*on_disconnect)();
    }
  }

  SigSlotConnection(SigSlotConnection&&) = default;
  SigSlotConnection& operator=(SigSlotConnection&&) = default;

  SigSlotConnection(const SigSlotConnection&) = delete;
  SigSlotConnection& operator=(const SigSlotConnection&) = delete;

private:
  sigslot::scoped_connection connection_;
  weak_ptr<OnDisconnect> on_disconnect_cb_;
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

  SigSlotSource(const FirstConnection& first_connection_cb,
      const LastDisconnection& last_disconnection_cb)
      : first_connection_(first_connection_cb),
        last_disconnection_(last_disconnection_cb) {
    // keep the disconnect callback function ptr for the entire source lifetime
    on_disconnect_cb_ =
        make_shared<OnDisconnect>(bind(&SigSlotSource::onDisconnect, this));
  }

  ~SigSlotSource() override = default;

  ConnectionPtr subscribe(TypeErasedCallbackPtr&& callback) override {
    auto connection =
        signal_.connect(&TypeErasedCallback::call, move(callback));
    if (first_connection_ && connectionCount() == 1) {
      first_connection_();
    }

    return make_shared<SigSlotConnection>(move(connection), on_disconnect_cb_);
  }

  void notify() override { signal_(); }

  size_t connectionCount() override { return signal_.slot_count(); }

  void onDisconnect() {
    if (last_disconnection_ && connectionCount() == 1) {
      last_disconnection_();
    }
  }

private:
  Dispatcher signal_;
  FirstConnection first_connection_ = nullptr;
  LastDisconnection last_disconnection_ = nullptr;
  shared_ptr<OnDisconnect> on_disconnect_cb_ = nullptr;
};

DecoupledSourcePtr makeDecoupledSource(
    const FirstConnection& first_connection_cb,
    const LastDisconnection& last_disconnection_cb) {
  return make_unique<SigSlotSource>(first_connection_cb, last_disconnection_cb);
}

}; // namespace Event_Model::details