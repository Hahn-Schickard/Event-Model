#ifndef __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP
#define __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP

#ifdef MULTITHREADED

#include "EventSourceInterface.hpp"
#include "JobHandler.hpp"

#include <memory>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <unordered_map>

namespace Event_Model {

template <typename EventType>
struct AsyncEventSource : EventSourceInterface<EventType> {
private:
  template <typename Type> struct ThreadSafeCallback {
    ThreadSafeCallback(HandleEventCallback<Type> &&callback)
        : callback_(std::move(callback)) {}

    void execute(std::shared_ptr<Type> argument) {
      std::unique_lock execution_lock(callback_mutex_);
      callback_(argument);
      {
        std::unique_lock set_in_use_lock(in_use_mutex_);
        in_use_ = false;
      }
      execute_condition_.notify_all();
    }

    void setInUse() {
      std::unique_lock set_in_use_lock(in_use_mutex_);
      in_use_ = true;
    }

    bool isInUse() {
      std::shared_lock in_use_check_lock(in_use_mutex_);
      return in_use_;
    }

    bool isNotInUse() { return !isInUse(); }

    void waitForExecution() {
      std::unique_lock execution_lock(callback_mutex_);
      execute_condition_.wait(execution_lock, [this] { return isNotInUse(); });
    }

  private:
    HandleEventCallback<Type> callback_;
    std::mutex callback_mutex_;
    std::shared_mutex in_use_mutex_;
    std::condition_variable execute_condition_;
    bool in_use_ = false;
  };
  template <typename Type>
  using ThreadSafeCallbackPtr = std::shared_ptr<ThreadSafeCallback<Type>>;

public:
  AsyncEventSource(JobHandler::ExceptionHandler handler)
      : job_handler_(JobHandler(handler)),
        job_handler_thread_(
            std::thread([](Stoppable *_stoppable) { _stoppable->start(); },
                        &job_handler_)) {}

  ~AsyncEventSource() {
    job_handler_.stop();
    job_handler_thread_.join();
  }

  virtual std::size_t
  attach(HandleEventCallback<EventType> &&listener_callback) override {
    last_id++;
    auto location = last_id;
    auto threadsafe_callback = std::make_shared<ThreadSafeCallback<EventType>>(
        std::move(listener_callback));
    listeners_.emplace(location, threadsafe_callback);
    return location;
  }

  virtual void detach(std::size_t callback_id) override {
    auto it = listeners_.find(callback_id);
    if (it != listeners_.end()) {
      auto callback = it->second;
      listeners_mutex_.lock();
      listeners_.erase(it);
      listeners_mutex_.unlock();
      if (callback->isInUse()) {
        callback->waitForExecution();
      }
    }
  }

protected:
  virtual void notify(EventPtr<EventType> event) override {
    bool exit_loop = false;
    auto it = listeners_.begin();
    do {
      listeners_mutex_.lock();
      if (it != listeners_.end()) {
        auto callback = it->second;
        callback->setInUse();
        it++;
        listeners_mutex_.unlock();

        auto completion_future = std::async(
            std::launch::async,
            [](ThreadSafeCallbackPtr<EventType> _callback,
               EventPtr<EventType> _event) { _callback->execute(_event); },
            callback, event);

        job_handler_.add(std::move(completion_future));
      } else {
        listeners_mutex_.unlock();
        exit_loop = true;
      }
    } while (!exit_loop);
  }

private:
  JobHandler job_handler_;
  std::thread job_handler_thread_;
  std::mutex listeners_mutex_;
  std::unordered_map<std::size_t, ThreadSafeCallbackPtr<EventType>> listeners_;
  std::size_t last_id = 0;
};

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP