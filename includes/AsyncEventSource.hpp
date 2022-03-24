#ifndef __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP
#define __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP

#ifdef MULTITHREADED

#include "EventSourceInterface.hpp"
#include "Stoppable/JobHandler.hpp"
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

    ThreadSafeCallback() = delete;

    ThreadSafeCallback(HandleEventCallback<Type> &&callback)
        : callback_(std::move(callback)) {}

    void execute(std::shared_ptr<Type> argument, size_t event_id) {
      {
        // Blocks from executing the callback, until current event id matches
        // the given event id
        std::unique_lock execution_lock(next_event_mutex);
        next_event_condition.wait(execution_lock, [this, event_id]() {
          return current_event_id == event_id;
        });
      }

      try {
        callback_(argument);
      } catch (...) {
        incramentCurrentEventId();
        throw;
      }
      incramentCurrentEventId();
    }

  private:
    void incramentCurrentEventId() {
      std::lock_guard event_id_lock(next_event_mutex);
      ++current_event_id;
      next_event_condition.notify_all();
    }

    HandleEventCallback<Type> callback_;
    std::size_t current_event_id = 0; // used for scheduling calls to execute
    std::mutex next_event_mutex;
    std::condition_variable next_event_condition;
  };

  using CalbackMap =
      Threadsafe::UnorderedMap<std::size_t, ThreadSafeCallback<EventType>>;
  using CalbackMapIterator = typename CalbackMap::iterator;

protected:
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

public:
  using ExceptionHandler =
      typename EventSourceInterface<EventType>::ExceptionHandler;

  AsyncEventSource(ExceptionHandler handler)
      : EventSourceInterface<EventType>(handler),
        job_handler_(JobHandler(this->handler_)),
        job_handler_thread_(
            std::thread([](Stoppable *_stoppable) { _stoppable->start(); },
                        &job_handler_)) {}

  virtual ~AsyncEventSource() {
    job_handler_.stop();
    job_handler_thread_.join();
  }

protected:
  virtual void notify(EventPtr<EventType> event) override {
    std::size_t event_no = (*next_event_no.lock())++;
    for (auto i = listeners_.begin(); i != listeners_.end(); ++i) {
      auto completion_future =
          std::async(std::launch::async,
                     [](CalbackMapIterator handler, EventPtr<EventType> event,
                        std::size_t event_no) {
                       handler->second.execute(event, event_no);
                     },
                     i, event, event_no);
      job_handler_.add(std::move(completion_future));
    }
  }

  bool hasListeners() override { return !(listeners_.empty()); }

  size_t currentListenerCount() override { return listeners_.size(); }

private:
  JobHandler job_handler_;
  std::thread job_handler_thread_;
  CalbackMap listeners_;
  Threadsafe::Resource<std::size_t> next_event_no =
      Threadsafe::Resource<std::size_t>(0);
  std::size_t last_id = 0;
};

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP