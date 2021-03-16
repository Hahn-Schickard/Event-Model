#ifndef __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP
#define __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP

#include <functional>
#include <memory>
#include <unordered_map>

namespace Event_Model {

template <typename EventType>
using HandleEventCallback = std::function<void(std::shared_ptr<EventType>)>;

template <typename EventType> struct EventSourceInterface {

  std::size_t attach(HandleEventCallback<EventType> &&listener_callback) {
    last_id++;
    auto location = last_id;
    listeners_.emplace(location, move(listener_callback));
    return location;
  }

  void detach(std::size_t callback_id) {
    listeners_.erase(listeners_.find(callback_id));
  }

protected:
  virtual void notify(std::shared_ptr<EventType> /*event*/) = 0;

  std::unordered_map<std::size_t, HandleEventCallback<EventType>> listeners_;

private:
  std::size_t last_id = 0;
};

template <typename EventType>
using EventSourceInterfacePtr = std::weak_ptr<EventSourceInterface<EventType>>;

} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP