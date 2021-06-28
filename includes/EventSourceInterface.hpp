#ifndef __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP
#define __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP

#include <functional>
#include <memory>

namespace Event_Model {

template <typename EventType>
using HandleEventCallback = std::function<void(std::shared_ptr<EventType>)>;
template <typename EventType> using EventPtr = std::shared_ptr<EventType>;

template <typename EventType, typename DetachHandle_>
struct EventSourceInterface {

  using DetachHandle = DetachHandle_;

  virtual DetachHandle attach(
    HandleEventCallback<EventType> &&listener_callback) = 0;

  virtual void detach(DetachHandle && callback_id) = 0;

protected:
  virtual void notify(EventPtr<EventType> /*event*/) = 0;
};

template <typename EventType, typename DetachHandle>
using EventSourceInterfacePtr
  = std::weak_ptr<EventSourceInterface<EventType,DetachHandle>>;

} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP