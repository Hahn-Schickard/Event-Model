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

#include "LoggerRepository.hpp"
#include <typeinfo>

namespace Event_Model {
template <typename EventType> std::string toString(EventPtr<EventType>) {
  return std::string();
}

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
      } catch (std::exception &ex) {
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

public:
  AsyncEventSource(JobHandler::ExceptionHandler handler)
      : job_handler_(JobHandler(handler)),
        job_handler_thread_(
            std::thread([](Stoppable *_stoppable) { _stoppable->start(); },
                        &job_handler_)) {
    std::string event_type = typeid(EventType).name();
    logger_ = HaSLL::LoggerRepository::getInstance().registerLoger(
        "AsyncEventSource" + std::to_string(instance_count_) + "<" +
        event_type + ">");
    ++instance_count_;
  }

  virtual ~AsyncEventSource() {
    job_handler_.stop();
    job_handler_thread_.join();
    logger_->log(HaSLL::SeverityLevel::DEBUG,
                 "All outgoing jobs have been cleared!");
  }

  virtual std::size_t
  attach(HandleEventCallback<EventType> &&listener_callback) override {
    last_id++;
    auto location = last_id;
    listeners_.emplace(location, std::move(listener_callback));
    logger_->log(HaSLL::SeverityLevel::DEBUG, "Attached a listener to id {}",
                 location);
    return location;
  }

  virtual void detach(std::size_t callback_id) override {
    auto it = listeners_.find(callback_id);
    if (it != listeners_.end()) {
      listeners_.erase(it);
      logger_->log(HaSLL::SeverityLevel::DEBUG,
                   "Detached a listener with id {}", callback_id);
    }
  }

protected:
  virtual void notify(EventPtr<EventType> event) override {
    std::size_t event_no = 0;
    {
      std::lock_guard lock(synchronization);
      event_no = next_event_no++;
    }
    logger_->log(HaSLL::SeverityLevel::DEBUG,
                 "Sending event {} notification to all listeners", event_no);
    for (auto i = listeners_.begin(); i != listeners_.end(); ++i) {
      auto completion_future = std::async(
          std::launch::async,
          [](CalbackMapIterator handler, EventPtr<EventType> event,
             std::size_t event_no, std::shared_ptr<HaSLL::Logger> logger_) {
            try {
              logger_->log(HaSLL::SeverityLevel::DEBUG,
                           "Dispatching event {} to Listener {}", event_no,
                           handler->first);
              handler->second.execute(event, event_no);
              logger_->log(HaSLL::SeverityLevel::DEBUG,
                           "Listener {} has handled event {}", handler->first,
                           event_no);
            } catch (std::exception &ex) {
              logger_->log(
                  HaSLL::SeverityLevel::DEBUG,
                  "Listener {} threw an exception {} while handling event {}",
                  handler->first, ex.what(), event_no);
              // make sure handler copy is deleted before rethrowing
              // handler = {};
              throw;
            }
          },
          i, event, event_no, logger_);
      job_handler_.add(std::move(completion_future),
                       std::string("Event ID:" + std::to_string(event_no) +
                                   " {" + toString(event) + "}"));
    }
  }

private:
  JobHandler job_handler_;
  std::thread job_handler_thread_;
  CalbackMap listeners_;
  std::size_t next_event_no = 0;
  std::size_t last_id = 0;
  std::mutex synchronization;
  static size_t instance_count_;
  std::shared_ptr<HaSLL::Logger> logger_;
};

template <typename EventType>
size_t AsyncEventSource<EventType>::instance_count_ = 0;

template <typename EventType>
using AsyncEventSourcePtr = std::shared_ptr<AsyncEventSource<EventType>>;

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP