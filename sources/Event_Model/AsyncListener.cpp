#include "details/AsyncListener.hpp"
#include "ThreadPool.hpp"

#include <algorithm>
#include <mutex>
#include <thread>
#include <vector>

namespace Event_Model::details {
namespace STP = Simple_Thread_Pool;
using namespace std;
using STPM = STP::Manager;

/**
 * @brief A conversion class that helps to convert
 * Event_Model::details::TypeErasedCallback into
 * Simple_Thread_Pool::TypeErasedCallable
 *
 */
struct CallableConvertible final : public STP::TypeErasedCallable {
  explicit CallableConvertible(TypeErasedCallbackPtr&& callback)
      : callback_(move(callback)) {}

  void call() const override { callback_->call(); }

private:
  TypeErasedCallbackPtr callback_;
};

/**
 * @brief Concrete implementation of the Event_Model::details::EventProcessor
 * PImpl
 *
 */
struct EventProcessorImpl final: public EventProcessor {
  explicit EventProcessorImpl(const ExceptionHandler& handler)
      : error_(handler) {}

  ~EventProcessorImpl() override  {
    while (!tryClear()) {
      this_thread::sleep_for(STPM::clearDuration());
    }
  }

  void priority(int8_t priority) override  { priority_ = priority; }

  void process(TypeErasedCallbackPtr&& callback) override  {
    auto callable = make_unique<CallableConvertible>(move(callback));
    auto result = STPM::submitTask(move(callable), priority_);
    {
      // ensure no one else can assign a result id, while we are assigning one
      unique_lock guard(mutex_);
      // keep track of tasks in a map, so we can block object destruction until
      // all of them were cleared
      futures_.push_back(move(result));
      tryClear();
    }
  }

private:
  /**
   * @brief Try to clear all of the dispatched event processing completion
   * tokens
   *
   * @return true - if all completion tokens were cleared
   * @return false - if some completion tokens were not cleared
   */
  bool tryClear() {
    auto remove_predicate = [error = error_](auto& future) {
      if (future.wait_for(STPM::clearDuration()) == future_status::ready) {
        try {
          // even though the future result is void, it can
          // still throw exceptions that someone needs to
          // handle. If the future::get() call throws, we let
          // the error handler deal with it
          future.get();
        } catch (...) {
          error(current_exception());
        }
        return true;
      } else {
        return false;
      }
    };
    futures_.erase(
        remove_if(futures_.begin(), futures_.end(), move(remove_predicate)),
        futures_.end());
    return futures_.empty();
  }

  ExceptionHandler error_;
  int8_t priority_ = 0;
  mutex mutex_;
  vector<future<void>> futures_;
};

EventProcessorPtr makeEventProcessor(
    const ExceptionHandler& exception_handler) {
  return make_unique<EventProcessorImpl>(exception_handler);
}

} // namespace Event_Model::details
