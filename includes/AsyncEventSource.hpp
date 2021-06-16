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
#include <cstdint>

namespace Event_Model {


template <typename Type> struct ThreadSafeCallback {

  using event_counter = size_t;
    /*
      We need to prevent collisions between simultaneously pending callbacks.
      As each callback has a memory footprint, size_t should suffice.
      Integer overflow is no concern, as we test with ==, not < or <=.
    */

  ThreadSafeCallback() = delete;

  ThreadSafeCallback(HandleEventCallback<Type> &&callback)
      : callback_(std::move(callback)) {}

  void execute(std::shared_ptr<Type> argument, event_counter event_no) {
    {
      std::unique_lock ef_lock(next_event_no_mutex);
      next_event_no_condition.wait(ef_lock,
        [this,event_no](){ return next_event_no == event_no; });
    }
    callback_(argument);
    std::lock_guard ef_lock(next_event_no_mutex);
    ++next_event_no;
    next_event_no_condition.notify_all();
      /*
        This notifies other threads that are also currently in this method.
        One of them might be the next in scheduling, in which case its
          next_event_no_condition.wait
        above may now succeed.
      */
  }

private:
  HandleEventCallback<Type> callback_;
  event_counter next_event_no = 0;  // used for scheduling calls to execute
  std::mutex next_event_no_mutex;
  std::condition_variable next_event_no_condition;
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
    listeners_.erase(std::move(handle),false);
  }

protected:
  virtual void notify(EventPtr<EventType> event) override {
    typename ThreadSafeCallback<EventType>::event_counter event_no;
    {
      std::lock_guard lock(synchronization);
      event_no = next_event_no++;
    }
    for (Handle i = listeners_.begin(); i != listeners_.end(); ++i) {
      /*
        We cannot use a range for loop, because we need to pass the actual i
        on to prevent premature termination of a concurrent detach.
      */
      auto completion_future = std::async(
        std::launch::async,
        [=]() mutable {
          /*
            Because i is captured by copy, *i is kept alive until the callback
            terminates. Hence a concurrent detach waits at least as long and
            can thus be used in the callback's resources' destructors.
          */
         i->execute(event, event_no);
         i = Handle();  // this affects only our captured copy of i
        });
      job_handler_.add(std::move(completion_future));
    }
  }

private:
  JobHandler job_handler_;
  std::thread job_handler_thread_;
  Threadsafe::List<ThreadSafeCallback<EventType>> listeners_;
  typename ThreadSafeCallback<EventType>::event_counter next_event_no = 0;
  std::mutex synchronization;
};

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP