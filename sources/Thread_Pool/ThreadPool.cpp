#include "ThreadPool.hpp"

#include <BS_thread_pool.hpp>

#include <mutex>

namespace Simple_Thread_Pool {
using namespace std;

/**
 * @brief Internal implementation details for Simple_Thread_Pool library
 *
 * Symbols, defined in this namespace SHOULD NOT be used outside the library
 * implementation
 *
 */
namespace details {
/**
 * @brief Concrete implementation of the
 * Simple_Thread_Pool::Manager::ExecutorInterface PImpl
 *
 */
struct BSExecutor final : public Manager::ExecutorInterface {
  explicit BSExecutor(uint8_t thread_count)
      : thread_pool_(make_unique<BS_ThreadPool>(thread_count)) {}

  ~BSExecutor() override {
    unique_lock guard(mx_);
    thread_pool_->purge();
    thread_pool_ = nullptr;
  }

  [[nodiscard]] future<void> submitTask(
      TypeErasedCallablePtr&& callback, int8_t priority) override {
    unique_lock guard(mx_);
    // use raw pointers, to create a copyable function
    auto* raw_ptr = callback.release();

    auto task = [raw_ptr]() {
      exception_ptr exception_ptr;

      try {
        raw_ptr->call();
      } catch (...) {
        exception_ptr = current_exception();
      }

      // make sure the raw_ptr is deleted
      delete raw_ptr;

      if (exception_ptr) {
        rethrow_exception(exception_ptr);
      }
    };

    return thread_pool_->submit_task(move(task), priority);
  }

private:
#ifdef __EVENT_MODEL_PRIORITY_QUEUE_CXX_17_7ADD
  using BS_ThreadPool = BS::priority_thread_pool;
#else
  using BS_ThreadPool = BS::light_thread_pool;
#endif
  using BS_ThreadPoolPtr = unique_ptr<BS_ThreadPool>;

  mutex mx_;
  BS_ThreadPoolPtr thread_pool_;
};
} // namespace details

void Manager::initialise(
    optional<Manager::Duration> duration, uint8_t thread_count) {
  if (!executor_) {
    if (thread::hardware_concurrency() < thread_count) {
      // use all available threads
      thread_count = 0;
    }
    executor_ = make_unique<details::BSExecutor>(thread_count);
  }

  if (duration) {
    clear_time_ = duration.value();
  }
}

void Manager::terminate() noexcept {
  if (executor_) {
    executor_.reset();
  }
}

[[nodiscard]] future<void> Manager::submitTask(
    TypeErasedCallablePtr&& callback, int8_t priority) {
  if (executor_) {
    if (callback) {
      return executor_->submitTask(move(callback), priority);
    } else {
      throw EmptyTaskCallable();
    }
  } else {
    throw ExecutorNotInstantiated();
  }
}

chrono::nanoseconds Manager::clearDuration() { return clear_time_; }

} // namespace Simple_Thread_Pool