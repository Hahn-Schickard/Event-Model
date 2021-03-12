#ifndef __GENERIC_EVENT_MODEL_HPP
#define __GENERIC_EVENT_MODEL_HPP

#include <memory>
#include <stdexcept>
#include <unordered_set>

namespace Event_Model {
template <typename EventType> class EventSourceInterface;
template <typename EventType>
using EventSourceInterfacePtr =
    std::shared_ptr<EventSourceInterface<EventType>>;

template <typename EventType> class EventListener {
  EventSourceInterfacePtr<EventType> broadcaster_;

public:
  EventListener(EventSourceInterfacePtr<EventType> broadcaster)
      : broadcaster_(broadcaster) {
    if (broadcaster)
      broadcaster_->attach(this);
    else
      throw std::invalid_argument(
          "EventSourceInterfacePtr can not be a nullptr.");
  }

  ~EventListener() { broadcaster_->detach(this); }

  virtual void handleEvent(std::shared_ptr<EventType>) = 0;
};

template <typename EventType>
using EventListenerPtr = EventListener<EventType> *;

template <typename EventType> class EventSourceInterface {
public:
  virtual ~EventSourceInterface() = default;

  void attach(EventListenerPtr<EventType> listener) {
    listeners_.insert(listener);
  }

  void detach(EventListenerPtr<EventType> listener) {
    listeners_.erase(listeners_.find(listener));
  }

protected:
  virtual void notify(std::shared_ptr<EventType> event) = 0;

  std::unordered_set<EventListenerPtr<EventType>> listeners_;
};
} // namespace Event_Model

#endif //__GENERIC_EVENT_MODEL_HPP