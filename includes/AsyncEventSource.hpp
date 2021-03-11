#ifndef __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP
#define __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP

#define MULTITHREADED
#ifdef MULTITHREADED

#include "EventModel.hpp"
#include "Stoppable.hpp"

#include <chrono>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>

namespace Event_Model {

using ExceptionHandler = std::function<void(const std::exception &)>;

template <typename EventType>
struct AsyncEventSource : public EventSourceInterface<EventType> {
  /**
   * @brief Sets job clearing check timeout to default value and a given
   * Exception handling function callback
   *
   * @param handler
   */
  AsyncEventSource(ExceptionHandler handler)
      : AsyncEventSource(handler, std::chrono::microseconds(10)) {}

  /**
   * @brief Sets job clearing check timeout and a given
   * Exception handling function callback.
   * Take note, the larger the value, the longer it will take to destroy this
   * object
   *
   * @param handler
   * @param timeout
   */
  AsyncEventSource(ExceptionHandler handler, std::chrono::microseconds timeout)
      : jobs_handler_(std::make_unique<JobsHandler>(handler, timeout)) {
    jobs_handler_thread_ = std::thread([&]() { jobs_handler_->start(); });
  }

  ~AsyncEventSource() {
    jobs_handler_->stop();
    jobs_handler_thread_.join(); // wait until cleaner is finished
  }

  void attach(EventListenerPtr<EventType> listener) final {
    listeners_.insert(listener);
  }

  void detach(EventListenerPtr<EventType> listener) final {
    listeners_.erase(listeners_.find(listener));
  }

protected:
  void notify(std::shared_ptr<EventType> event) final {
    for (auto listener : listeners_) {
      auto completion_future =
          std::async(std::launch::async,
                     [](EventListenerPtr<EventType> listener,
                        std::shared_ptr<EventType> event) {
                       listener->handleEvent(event);
                     },
                     listener, event);
      jobs_handler_->addJob(std::move(completion_future));
    }
  }

private:
  class JobsHandler : public Stoppable {
    ExceptionHandler handler_;
    std::chrono::microseconds clear_timeout_;
    std::mutex jobs_mutex_;
    std::deque<std::future<void>> jobs_;

    void cleanup() {
      for (auto it = jobs_.begin(); it < jobs_.end(); it++) {
        auto status = it->wait_for(clear_timeout_);
        if (status == std::future_status::ready) {
          std::lock_guard deletion_lock(
              jobs_mutex_); // lock it so notify, does not expand vector size,
          // moving the end iterator position
          try {
            it->get(); // cleanup the allocated memory
          } catch (std::exception &ex) {
            handler_(std::move(ex));
          }
          jobs_.erase(it);
        }
      }
    }

    void clearAll() {
      for (auto it = jobs_.begin(); it < jobs_.end(); it++) {
        try {
          it->get(); // this will block until job is completed, might need to
                     // add cancelation flag to EventListener's handleEvent
                     // method as well
        } catch (std::exception &ex) {
          handler_(std::move(ex));
        }
        jobs_.erase(it);
      }
    }

  public:
    JobsHandler(ExceptionHandler handler,
                std::chrono::microseconds clear_timeout)
        : Stoppable(), handler_(handler), clear_timeout_(clear_timeout) {}

    void run() override final {
      std::this_thread::sleep_for(
          std::chrono::microseconds(1)); // sleep during initialization
      while (!stopRequested()) {
        // maybe wait for a conditional_variable?
        if (jobs_.empty()) {
          std::this_thread::sleep_for(clear_timeout_);
        } else {
          cleanup();
        }
      }
      clearAll();
    };

    void addJob(std::future<void> completion_future) {
      std::lock_guard expansion_lock(
          jobs_mutex_); // lock it so cleaner does not un erase something
      jobs_.push_back(move(completion_future));
    }
  };

  std::unordered_set<EventListenerPtr<EventType>> listeners_;
  std::unique_ptr<JobsHandler> jobs_handler_;
  std::thread jobs_handler_thread_;
};

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP