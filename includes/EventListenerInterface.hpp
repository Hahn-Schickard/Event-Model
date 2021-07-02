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
      : runtime_error("No real handleEvent() could be found, thus base "
                      "EventListenerInterface::handleEvent() implementation "
                      "was called instead.") {}
};

template <typename EventType> struct EventListenerInterface {
  EventListenerInterface(EventSourceInterfacePtr<EventType> source)
      : broadcaster_(source) {
    if (auto event_source = broadcaster_.lock()) {
      auto callback = std::bind(&EventListenerInterface::handleEvent, this,
                                std::placeholders::_1);
      callback_id_ = event_source->attach(std::move(callback));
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
  virtual void handleEvent(std::shared_ptr<EventType> /*event*/) {
    throw CalledBaseHandleEventImplementation();
  }

private:
  EventSourceInterfacePtr<EventType> broadcaster_;
  std::size_t callback_id_;
};
} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_LISTENER_INTERFACE_HPP
