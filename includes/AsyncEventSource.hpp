#ifndef __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP
#define __EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP

#define MULTITHREADED
#ifdef MULTITHREADED

#include "EventModel.hpp"
#include "Stoppable.hpp"

#include <chrono>
#include <future>
#include <memory>
#include <shared_mutex>
#include <vector>

namespace Event_Model {

template <typename EventType>
struct AsyncEventSource : public EventSourceInterface<EventType> {
  /**
   * @brief Sets job clearing check timeout to default value
   *
   */
  AsyncEventSource() : AsyncEventSource(std::chrono::microseconds(10)) {}

  /**
   * @brief Sets job clearing check timeout.
   * Take note, the larger the value, the longer each check will take
   *
   * @param timeout
   */
  AsyncEventSource(std::chrono::microseconds timeout)
      : cleaner_(std::make_unique<JobCleaner>(timeout, jobs_mutex_, jobs_)) {
    cleaner_thread_ = std::thread([&]() { cleaner_->start() });
  }

  ~AsyncEventSource() {
    cleaner_->stop();
    cleaner_thread_.join(); // wait until cleaner is finished
    for (auto it = jobs_->begin(); it < jobs_->end(); it++) {
      it->get(); // this will block until job is completed, might need to add
                 // cancelation flag to EventListener's handleEvent method as
                 // well
      jobs_->erase(it);
    }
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
      auto completion_future = std::async(
          std::launch::async,
          [](EventListenerPtr<EventType> listener,
             std::shared_ptr<EventType> event) { listener->handleEvent(event) },
          listener, event);
      std::lock_guard expansion_lock(
          jobs_mutex_); // lock it so cleaner does not un erase something
      jobs_->push_back(std::move(completion_future));
    }
  }

private:
  std::unordered_set<EventListenerPtr<EventType>> listeners_;
  std::vector<std::future<void>> jobs_;
  std::shared_mutex jobs_mutex_;
  std::unique_ptr<Stoppable::Stoppable> cleaner_;
  std::thread cleaner_thread_;

  class JobCleaner : public Stoppable::Stoppable {
    std::chrono::microseconds clear_timeout_;
    std::shared_mutex jobs_mutex_;
    std::shared_ptr<std::vector<std::future<void>>> jobs_;

    void cleanup() {
      for (auto it = jobs_->begin(); it < jobs_->end(); it++) {
        auto status = it->wait_for(clear_timeout_);
        if (status == std::future_status::ready) {
          it->get(); // cleanup the allocated memory
          std::lock_guard deletion_lock(
              jobs_mutex_); // lock it so notify, does not expand vector size,
                            // moving the end iterator position
          jobs_->erase(it);
        }
      }
    }

  public:
    JobCleaner(std::chrono::microseconds clear_timeout,
               std::shared_mutex jobs_mutex,
               std::shared_ptr<std::vector<std::future<void>>> jobs)
        : Stoppable(), jobs_(jobs) {}

    void run() override {
      while (!stopRequested()) {
        cleanup();
      }
    };
  };
};

} // namespace Event_Model
#endif

#endif //__EVENT_MODEL_ASYNC_EVENT_SOURCE_HPP