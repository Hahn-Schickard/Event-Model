#ifndef __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP
#define __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP

#ifdef MULTITHREADED

#include "EventSourceInterface.hpp"
#include "JobHandler.hpp"

#include <deque>
#include <memory>
#include <thread>

namespace Event_Model {

template <typename EventType>
struct AsyncEventSource : EventSourceInterface<EventType> {
  using ExceptionHandler = std::function<void(const std::exception &)>;

  AsyncEventSource(ExceptionHandler handler)
      : exception_handler_(handler),
        job_handler_thread_(
            std::thread([](Stoppable *_stoppable) { _stoppable->start(); },
                        &job_handler_)) {}

  ~AsyncEventSource() {
    job_handler_.stop();
    job_handler_thread_.join();
  }

protected:
  virtual void notify(EventPtr<EventType> event) override {
    for (auto listener : this->listeners_) {
      std::weak_ptr<HandleEventCallback<EventType>> handleEventPtr =
          listener.second;

      auto event_handler = std::thread(
          [handleEventPtr](ExceptionHandler _handler,
                           EventPtr<EventType> _event) {
            try {
              if (auto callback = handleEventPtr.lock()) {
                (*callback)(_event);
              }
            } catch (std::exception &ex) {
              _handler(std::move(ex));
            }
          },
          exception_handler_, event);

      job_handler_.add(std::move(event_handler));
    }
  }

private:
  ExceptionHandler exception_handler_;
  JobHandler job_handler_ = JobHandler();
  std::thread job_handler_thread_;
};

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP