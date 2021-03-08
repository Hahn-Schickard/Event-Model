#ifndef __EVENT_MODEL_EVENT_SOURCE_HPP
#define __EVENT_MODEL_EVENT_SOURCE_HPP

#include "EventModel.hpp"

namespace Event_Model {
template <typename EventType>
class EventSource : public EventSourceInterface<EventType> {
  std::unordered_set<EventListenerPtr<EventType>> listeners_;

public:
  void attach(EventListenerPtr<EventType> listener) final {
    listeners_.insert(listener);
  }

  void detach(EventListenerPtr<EventType> listener) final {
    listeners_.erase(listeners_.find(listener));
  }

protected:
  void notify(std::shared_ptr<EventType> event) final {
    for (auto listener : listeners_) {
      listener->handleEvent(event);
    }
  }
};

} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_SOURCE_HPP