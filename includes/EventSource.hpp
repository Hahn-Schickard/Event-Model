#ifndef __EVENT_MODEL_EVENT_SOURCE_HPP
#define __EVENT_MODEL_EVENT_SOURCE_HPP

#include "EventSourceInterface.hpp"

namespace Event_Model {
template <typename EventType>
struct EventSource : EventSourceInterface<EventType> {
protected:
  virtual void notify(std::shared_ptr<EventType> event) override {
    for (auto listener : this->listeners_) {
      listener.second(event);
    }
  }
};

template <typename EventType>
using EventSourcePtr = std::shared_ptr<EventSource<EventType>>;

} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_SOURCE_HPP