#ifndef __SIMPLE_THREAD_POOL_SINGLETON_HPP
#define __SIMPLE_THREAD_POOL_SINGLETON_HPP

#include <chrono>
#include <cstdint>
#include <future>
#include <memory>
#include <optional>
#include <stdexcept>

/**
 * @brief Publicly accessible symbols of Simple_Thread_Pool library
 *
 */
namespace Simple_Thread_Pool {
/**
 * @brief Indicates that no thread-pool executor was set
 *
 * Call Simple_Thread_Pool::Manager::initialise() to set up an executor
 *
 */
struct ExecutorNotInstantiated : std::invalid_argument {
  ExecutorNotInstantiated()
      : invalid_argument("Thread-pool executor is not instantiated") {}
};

/**
 * @brief Indicates that a given task callable was not initialized
 *
 */
struct EmptyTaskCallable : std::invalid_argument {
  EmptyTaskCallable() : invalid_argument("Given task callable is empty") {}
};

/**
 * @brief Wrapper interface that is used to erase
 * Simple_Thread_Pool::Manager::ExecutorInterface::submitTask() callable
 * argument type
 *
 * It is used to avoid having to implement the
 * Simple_Thread_Pool::Manager::submitTask() method as a templated function
 *
 */
struct TypeErasedCallable {
  virtual ~TypeErasedCallable() = default;

  virtual void call() const = 0;
};

using TEC = TypeErasedCallable;
using TypeErasedCallablePtr = std::unique_ptr<TEC>;
using TEC_Ptr = TypeErasedCallablePtr;

/**
 * @brief A singleton-like thread-pool manager interface
 *
 * Used to hide the concrete thread-pool implementation details and provide a
 * generic way of submiting tasks with the ability to wait for their execution
 *
 */
struct Manager {
  /**
   * @brief Pimpl interface for the thread-pool executor. Used internally to
   * hide the thread-pool implementation details
   *
   * @note Do not use outside of the implementation details
   */
  struct ExecutorInterface {
    virtual ~ExecutorInterface() = default;

    virtual std::future<void> submitTask(TEC_Ptr&&, int8_t) = 0;
  };

  using Duration = std::chrono::nanoseconds;

  /**
   * @brief Used to setup the internal thread-pool executor
   *
   * If the thread-pool executor was already setup, updates the clear duration
   * if needed
   *
   * @attention This method must be called before any tasks are submitted to the
   * thread-pool executor
   *
   * @param duration - does not change the clear duration if set to std::nullopt
   * @param thread_count - uses all available thread if set to 0 or more than
   * available thread count
   */
  static void initialise(std::optional<Duration> duration = std::nullopt,
      uint8_t thread_count = 0);

  /**
   * @brief Destroys the internal thread-pool executor if one was setup with
   * Simple_Thread_Pool::Manager::initialise() method call. Does nothing if no
   * internal thread-pool executor was set up
   *
   * @attention Call this method before program is shutdown to avoid memory
   * leaks
   *
   */
  static void terminate() noexcept;

  ///@cond Do not document this block
  Manager() = delete;
  ~Manager() = delete;
  Manager(const Manager&) = delete;
  Manager(Manager&&) = delete;
  Manager& operator=(const Manager&) = delete;
  Manager& operator=(Manager&&) = delete;
  ///@endcond

  /**
   * @brief Submits a given task to the internal thread-pool executor and
   * returns a std::future<void> as a completion token
   *
   * @attention The completion token MAY throw any exception if the underlying
   * callback implementation throws exceptions
   *
   * @throws Simple_Thread_Pool::ExecutorNotInstantiated if
   * Manager::initialise() was not called
   * @throws Simple_Thread_Pool::EmptyTaskCallable if given callback is not set
   *
   * @param callback - executable task wrapper
   * @param priority - execution priority, higher value means higher priority, 0
   * represents normal priority
   * @return std::future<void> - task completion token
   */
  [[nodiscard]] static std::future<void> submitTask(
      TypeErasedCallablePtr&& callback, int8_t priority = 0);

  /**
   * @brief A helper method that returns a standard duration that can be used to
   * wait for completion token
   *
   * @attention This method is not used internally
   *
   * @return std::chrono::nanoseconds
   */
  static std::chrono::nanoseconds clearDuration();

private:
  using ExecutorPtr = std::unique_ptr<ExecutorInterface>;

  inline static Duration clear_time_ = Duration(200);
  inline static ExecutorPtr executor_ = {};
};

} // namespace Simple_Thread_Pool

#endif //__SIMPLE_THREAD_POOL_SINGLETON_HPP
