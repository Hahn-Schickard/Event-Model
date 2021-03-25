#ifndef __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP
#define __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP

#ifdef MULTITHREADED

#include "EventSourceInterface.hpp"

#include <memory>
#include <thread>

namespace Event_Model {

template <typename EventType>
struct AsyncEventSource : EventSourceInterface<EventType> {
protected:
  virtual void notify(EventPtr<EventType> event) override {
    for (auto listener : this->listeners_) {
      // Resolve callback before passing it to async ctor
      HandleEventCallback<EventType> handleEvent = listener.second;
      auto independant_thread = std::thread(handleEvent, event);
      independant_thread.detach();
    }
  }
};

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP