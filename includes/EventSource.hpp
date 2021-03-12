#ifndef __EVENT_MODEL_EVENT_SOURCE_HPP
#define __EVENT_MODEL_EVENT_SOURCE_HPP

#include "EventModel.hpp"

namespace Event_Model {
template <typename EventType>
class EventSource : public EventSourceInterface<EventType> {
protected:
  void notify(std::shared_ptr<EventType> event) final {
    for (auto listener : this->listeners_) {
      listener->handleEvent(event);
    }
  }
};

} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_SOURCE_HPP