#ifndef __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP
#define __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP

#include <functional>
#include <memory>
#include <unordered_map>

namespace Event_Model {

template <typename EventType>
using HandleEventCallback = std::function<void(std::shared_ptr<EventType>)>;
template <typename EventType>
using HandleEventCallbackPtr = std::shared_ptr<HandleEventCallback<EventType>>;
template <typename EventType> using EventPtr = std::shared_ptr<EventType>;

template <typename EventType> struct EventSourceInterface {

  virtual std::size_t
  attach(HandleEventCallbackPtr<EventType> &&listener_callback) {
    last_id++;
    auto location = last_id;
    listeners_.emplace(location, listener_callback);
    return location;
  }

  virtual void detach(std::size_t callback_id) {
    auto it = listeners_.find(callback_id);
    if (it != listeners_.end()) {
      listeners_.erase(it);
    }
  }

protected:
  virtual void notify(EventPtr<EventType> /*event*/) = 0;

  std::unordered_map<std::size_t, HandleEventCallbackPtr<EventType>> listeners_;

private:
  std::size_t last_id = 0;
};

template <typename EventType>
using EventSourceInterfacePtr = std::weak_ptr<EventSourceInterface<EventType>>;

} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP