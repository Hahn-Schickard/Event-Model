#ifndef __EVENT_MODEL_EVENT_SOURCE_HPP
#define __EVENT_MODEL_EVENT_SOURCE_HPP

#include "EventSourceInterface.hpp"

#include <unordered_map>

namespace Event_Model {
template <typename EventType>
struct EventSource : EventSourceInterface<EventType> {
  using ExceptionHandler = std::function<void(std::exception_ptr)>;

  EventSource(ExceptionHandler handler) : handler_(handler) {}

protected:
  virtual void notify(EventPtr<EventType> event) override {
    for (auto listener : listeners_) {
      try {
        listener.second(event);
      } catch (...) {
        handler_(std::current_exception());
      }
    }
  }

  bool hasListeners() { return !(listeners_.empty()); }

  size_t currentListenerCount() { return listeners_.size(); }

private:
  virtual std::size_t
  attach(HandleEventCallback<EventType> &&listener_callback) override {
    last_id++;
    auto location = last_id;
    listeners_.emplace(location, listener_callback);
    return location;
  }

  virtual void detach(std::size_t callback_id) override {
    auto it = listeners_.find(callback_id);
    if (it != listeners_.end()) {
      listeners_.erase(it);
    }
  }

  ExceptionHandler handler_;
  std::unordered_map<std::size_t, HandleEventCallback<EventType>> listeners_;
  std::size_t last_id = 0;
};

template <typename EventType>
using EventSourcePtr = std::shared_ptr<EventSource<EventType>>;

} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_SOURCE_HPP