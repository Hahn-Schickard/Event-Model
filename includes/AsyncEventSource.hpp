#ifndef __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP
#define __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP

#ifdef MULTITHREADED

#include "EventSourceInterface.hpp"
#include "TaskHandler.hpp"

#include <functional>
#include <memory>

namespace Event_Model {

template <typename EventType>
struct AsyncEventSource : EventSourceInterface<EventType> {
  AsyncEventSource() = delete;

  /**
   * @brief Sets job clearing check timeout to default value and a given
   * Exception handling function callback
   *
   * @param handler
   */
  AsyncEventSource(std::function<void(const std::exception &)> handler)
      : handler_(TaskHandler<EventType>(handler)) {
    handler_thread_ = std::thread(
        [](Stoppable *stoppable) { stoppable->start(); }, &handler_);
  }

  ~AsyncEventSource() {
    handler_.stop();
    handler_thread_.join(); // wait until cleaner is finished
  }

protected:
  virtual void notify(EventPtr<EventType> event) override {
    for (auto listener : this->listeners_) {
      // Resolve callback before passing it to async ctor
      HandleEventCallback<EventType> handleEvent = listener.second;
      auto task = Task<EventType>(handleEvent, event);
      handler_.addTask(std::move(task));
    }
  }

private:
  TaskHandler<EventType> handler_;
  std::thread handler_thread_;
};

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP