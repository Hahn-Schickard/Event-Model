#ifndef __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP
#define __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP

#ifdef MULTITHREADED

#include "EventSourceInterface.hpp"
#include "JobHandler.hpp"
#include "List.hpp"

#include <memory>
#include <mutex>
#include <shared_mutex>
#include <thread>

namespace Event_Model {


template <typename Type> struct ThreadSafeCallback {
  ThreadSafeCallback() = delete;

  ThreadSafeCallback(HandleEventCallback<Type> &&callback)
      : callback_(std::move(callback)) {}

  void prepare_execute() {
    callback_mutex_.lock();
  }

  void execute(std::shared_ptr<Type> argument) {
    callback_(argument);
    callback_mutex_.unlock();
  }

private:
  HandleEventCallback<Type> callback_;
  std::mutex callback_mutex_;
};


template <typename EventType>
struct AsyncEventSource : EventSourceInterface<
  EventType,
  typename Threadsafe::List<ThreadSafeCallback<EventType>>::iterator>
{
public:
  using Handle =
    typename Threadsafe::List<ThreadSafeCallback<EventType>>::iterator;

  AsyncEventSource(JobHandler::ExceptionHandler handler)
      : job_handler_(JobHandler(handler)),
        job_handler_thread_(
            std::thread([](Stoppable *_stoppable) { _stoppable->start(); },
                        &job_handler_)) {}

  virtual ~AsyncEventSource() {
    job_handler_.stop();
    job_handler_thread_.join();
  }

  virtual Handle attach(
    HandleEventCallback<EventType> && listener_callback) override
  {
    return listeners_.emplace_front(std::move(listener_callback));
  }

  virtual void detach(Handle && handle) override {
    listeners_.erase(std::move(handle),true);
  }

protected:
  virtual void notify(EventPtr<EventType> event) override {
    for (Handle i = listeners_.begin(); i != listeners_.end(); ++i) {
      /*
        We cannot use a range for loop, because we need to pass the actual i
        on to prevent premature termination of a concurrent detach.
      */

      i->prepare_execute();

      auto completion_future = std::async(
        std::launch::async,
        [](Handle handle, EventPtr<EventType> _event)
          {
            /*
              By virtue of handle, *i is kept alive until the callback
              terminates. Hence a concurrent detach waits at least as long and
              can thus be used in the callback's resources' destructor.
            */
           handle->execute(_event);
           handle.reset();
          },
        i, event);
      job_handler_.add(std::move(completion_future));
    }
  }

private:
  JobHandler job_handler_;
  std::thread job_handler_thread_;
  Threadsafe::List<ThreadSafeCallback<EventType>> listeners_;
};

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP