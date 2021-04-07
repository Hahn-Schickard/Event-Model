#ifndef __EVENT_MODEL_EVENT_LISTENER_INTERFACE_HPP
#define __EVENT_MODEL_EVENT_LISTENER_INTERFACE_HPP

#include "EventSourceInterface.hpp"

namespace Event_Model {
struct EventSourceIsNotInstantiated : std::runtime_error {
  EventSourceIsNotInstantiated()
      : runtime_error("Event source is not instantiated.") {}
};

template <typename EventType> struct EventListenerInterface {
  EventListenerInterface(EventSourceInterfacePtr<EventType> source)
      : broadcaster_(source) {
    if (auto event_source = broadcaster_.lock()) {
      auto callback = std::bind(&EventListenerInterface::handleEvent, this,
                                std::placeholders::_1);
      auto callback_ptr =
          std::make_shared<HandleEventCallback<EventType>>(callback);
      callback_id_ = event_source->attach(std::move(callback_ptr));
    } else {
      throw EventSourceIsNotInstantiated();
    }
  }

  ~EventListenerInterface() {
    if (auto event_source = broadcaster_.lock()) {
      event_source->detach(callback_id_);
    }
  }

protected:
  virtual void handleEvent(std::shared_ptr<EventType> /*event*/) = 0;

private:
  EventSourceInterfacePtr<EventType> broadcaster_;
  std::size_t callback_id_;
};
} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_LISTENER_INTERFACE_HPP