#ifndef __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP
#define __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP

#ifdef MULTITHREADED

#include "EventSourceInterface.hpp"
#include "JobHandler.hpp"
#include "Threadsafe_Containers/UnorderedMap.hpp"

#include <cstdint>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <thread>

namespace Event_Model {

template <typename EventType>
struct AsyncEventSource : EventSourceInterface<EventType> {
private:
  /**
   * @brief Encapsulated class, that wraps the provided Listener handleEvent()
   * functor in a thread and exception safe manner.
   *
   * @tparam Type - specifies the Event type
   */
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
      next_event_no_condition.wait(
          ef_lock, [this, event_no]() { return next_event_no == event_no; });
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
  event_counter next_event_no = 0; // used for scheduling calls to execute
  std::mutex next_event_no_mutex;
  std::condition_variable next_event_no_condition;
};

  using CalbackMap =
      Threadsafe::UnorderedMap<std::size_t, ThreadSafeCallback<EventType>>;
  using CalbackMapIterator = typename CalbackMap::iterator;

public:
  AsyncEventSource(JobHandler::ExceptionHandler handler)
      : job_handler_(JobHandler(handler)),
        job_handler_thread_(
            std::thread([](Stoppable *_stoppable) { _stoppable->start(); },
                        &job_handler_)) {}

  virtual ~AsyncEventSource() {
    job_handler_.stop();
    job_handler_thread_.join();
  }

  virtual std::size_t
  attach(HandleEventCallback<EventType> &&listener_callback) override {
    last_id++;
    auto location = last_id;
    listeners_.emplace(location, std::move(listener_callback));
    return location;
  }

  virtual void detach(std::size_t callback_id) override {
    auto it = listeners_.find(callback_id);
    if (it != listeners_.end()) {
      listeners_.erase(it);
    }
  }

protected:
  virtual void notify(EventPtr<EventType> event) override {
    std::size_t event_no = 0;
    {
      std::lock_guard lock(synchronization);
      event_no = next_event_no++;
    }
    for (auto i = listeners_.begin(); i != listeners_.end(); ++i) {
      auto completion_future = std::async(
          std::launch::async,
          [](CalbackMapIterator handler, EventPtr<EventType> event,
             std::size_t event_no, std::shared_ptr<HaSLL::Logger> logger_) {
            try {
              handler->second.execute(event, event_no);
            } catch (std::exception &ex) {
            }
          },
          i, event, event_no, logger_);
    }
  }

private:
  JobHandler job_handler_;
  std::thread job_handler_thread_;
  CalbackMap listeners_;
  std::size_t next_event_no = 0;
  std::size_t last_id = 0;
  std::mutex synchronization;
};

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP