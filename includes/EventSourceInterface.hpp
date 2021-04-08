#ifndef __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP
#define __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP

#include <functional>
#include <memory>

namespace Event_Model {

template <typename EventType>
using HandleEventCallback = std::function<void(std::shared_ptr<EventType>)>;
template <typename EventType> using EventPtr = std::shared_ptr<EventType>;

template <typename EventType> struct EventSourceInterface {

  virtual std::size_t
  attach(HandleEventCallback<EventType> &&listener_callback) = 0;

  virtual void detach(std::size_t callback_id) = 0;

protected:
  virtual void notify(EventPtr<EventType> /*event*/) = 0;
};

template <typename EventType>
using EventSourceInterfacePtr = std::weak_ptr<EventSourceInterface<EventType>>;

} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP