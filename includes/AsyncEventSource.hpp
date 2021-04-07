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
  AsyncEventSource(JobHandler::ExceptionHandler handler)
      : job_handler_(JobHandler(handler)),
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
          listener.second; // acquire as a weak_ptr

      auto completion_future =
          std::async(std::launch::async,
                     [handleEventPtr](EventPtr<EventType> _event) {
                       // check if listener is still alive
                       if (auto callback = handleEventPtr.lock()) {
                         (*callback)(_event);
                       }
                     },
                     event);

      job_handler_.add(std::move(completion_future));
    }
  }

private:
  JobHandler job_handler_;
  std::thread job_handler_thread_;
};

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP