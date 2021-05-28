#ifndef __EVENT_MODEL_EVENT_LISTENER_INTERFACE_HPP
#define __EVENT_MODEL_EVENT_LISTENER_INTERFACE_HPP

#include "EventSourceInterface.hpp"

#include <stdexcept>

namespace Event_Model {
struct EventSourceIsNotInstantiated : std::runtime_error {
  EventSourceIsNotInstantiated()
      : runtime_error("Event source is not instantiated.") {}
};

template <typename EventType, typename Handle>
struct EventListenerInterface {
  EventListenerInterface() = delete;

  template<class ... Args>
  EventListenerInterface(
      EventSourceInterfacePtr<EventType,Handle> source,
      Args && ... callback_constructor_args)
    : broadcaster_(source),
      callback(std::forward<Args>(callback_constructor_args) ...)
  {
    if (auto event_source = broadcaster_.lock()) {
      callback_id_ = event_source->attach(
        HandleEventCallback<EventType>(callback));
    } else {
      throw EventSourceIsNotInstantiated();
    }
  }

protected:
  ~EventListenerInterface() {
    if (auto event_source = broadcaster_.lock()) {
      event_source->detach(std::move(callback_id_));
    }
  }

private:
  EventSourceInterfacePtr<EventType, Handle> broadcaster_;
  Handle callback_id_;
  HandleEventCallback<EventType> callback;
};
} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_LISTENER_INTERFACE_HPP