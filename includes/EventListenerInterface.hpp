#ifndef __EVENT_MODEL_EVENT_LISTENER_INTERFACE_HPP
#define __EVENT_MODEL_EVENT_LISTENER_INTERFACE_HPP

#include "EventSourceInterface.hpp"

#include <stdexcept>

namespace Event_Model {
struct EventSourceIsNotInstantiated : std::runtime_error {
  EventSourceIsNotInstantiated()
      : runtime_error("Event source is not instantiated.") {}
};

struct CalledBaseHandleEventImplementation : std::runtime_error {
  CalledBaseHandleEventImplementation()
    : runtime_error(
        "No real handleEvent() could be found, thus base "
        "EventListenerInterface::handleEvent() implementation "
        "was called instead.")
    {}
};

template <typename EventType>
struct EventListenerInterface {
  EventListenerInterface() = delete;
  EventListenerInterface(GenericEventSourcePtr<EventType> source)
  {
    if (auto event_source = source.lock()) {
      auto callback = std::bind(
        &EventListenerInterface::handleEvent, this,
        std::placeholders::_1);
      detach = event_source->attach(std::move(callback));
    } else {
      throw EventSourceIsNotInstantiated();
    }
  }

  ~EventListenerInterface() {
    detach();
  }

private:
  typename GenericEventSourceInterface<EventType>::detacher detach;

protected:
  virtual void handleEvent(std::shared_ptr<EventType> /*event*/) {
    throw CalledBaseHandleEventImplementation();
  }
};
} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_LISTENER_INTERFACE_HPP