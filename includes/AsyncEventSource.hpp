#ifndef __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP
#define __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP

#ifdef MULTITHREADED

#include "EventSourceInterface.hpp"

#include <memory>
#include <thread>
#include <vector>

namespace Event_Model {

template <typename EventType>
struct AsyncEventSource : EventSourceInterface<EventType> {
  using ExceptionHandler = std::function<void(const std::exception &)>;

  AsyncEventSource(ExceptionHandler handler) : exception_handler_(handler) {}

  ~AsyncEventSource() { clearHandlers(); }

protected:
  virtual void notify(EventPtr<EventType> event) override {
    clearHandlers();
    for (auto listener : this->listeners_) {
      // Resolve callback before passing it to async ctor
      HandleEventCallback<EventType> handleEvent = listener.second;

      auto event_handler = std::thread(
          [handleEvent](ExceptionHandler _handler, EventPtr<EventType> _event) {
            try {
              handleEvent(_event);
            } catch (std::exception &ex) {
              _handler(std::move(ex));
            }
          },
          exception_handler_, event);

      event_handlers_.push_back(std::move(event_handler));
    }
  }

private:
  void clearHandlers() {
    for (auto &event_handler : event_handlers_) {
      if (event_handler.joinable()) {
        event_handler.join();
      }
    }
  }

  ExceptionHandler exception_handler_;
  std::vector<std::thread> event_handlers_;
};

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP