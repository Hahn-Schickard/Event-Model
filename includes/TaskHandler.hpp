#ifndef __ASYNC_TASK_HANDLER_HPP
#define __ASYNC_TASK_HANDLER_HPP

#include "Stoppable.hpp"

#include <chrono>
#include <deque>
#include <future>
#include <thread>

#include <iostream>

using ExceptionHandler = std::function<void(const std::exception &)>;
template <typename T> using Callable = std::function<void(std::shared_ptr<T>)>;

template <typename T> struct Task {
  std::packaged_task<void(std::shared_ptr<T>)> packaged_task_;
  std::shared_ptr<T> arg_;

  Task() = delete;

  Task(Callable<T> task, std::shared_ptr<T> arg)
      : packaged_task_(std::packaged_task<void(std::shared_ptr<T>)>(task)),
        arg_(arg) {}
};

template <typename T> struct TaskHandler : public Stoppable {
  TaskHandler() = delete;

  TaskHandler(
      ExceptionHandler handler,
      std::chrono::microseconds clear_timeout = std::chrono::microseconds(10))
      : Stoppable(), handler_(handler), clear_timeout_(clear_timeout) {}

  void addTask(Task<T> &&task) {
    std::cout << "Assignign a task!" << std::endl;
    tasks_.push_back(std::move(task));
  }

private:
  using TaskCleared = std::future<void>;

  void run() override final {
    std::cout << "Starting TaskHandler" << std::endl;
    while (!stopRequested()) {
      issueTasks();
      tryClearStates();
    }
    clearAll();
    std::cout << "TaskHandler Stopped" << std::endl;
  };

  void issueTasks() {
    while (!tasks_.empty()) {
      auto task = std::move(tasks_.front());
      tasks_.pop_front();
      states_.push_back(task.packaged_task_.get_future());
      std::thread executor(std::move(task.packaged_task_), task.arg_);
      executor.detach();
    }
  }

  void tryClearStates() {
    for (auto state = states_.begin(); state < states_.end(); state++) {
      auto cleared = state->wait_for(clear_timeout_);
      if (cleared == std::future_status::ready) {
        try {
          state->get(); // check for thrown exception
        } catch (std::exception &ex) {
          handler_(std::move(ex));
        }
        states_.erase(state);
      }
    }
  }

  void clearAll() {
    for (auto state = states_.begin(); state < states_.end(); state++) {
      try {
        state->get(); // this will block until job is completed, might need to
                      // add cancelation flag to EventListener's handleEvent
                      // method as well
      } catch (std::exception &ex) {
        handler_(std::move(ex));
      }
      states_.erase(state);
    }
  }

  ExceptionHandler handler_;
  std::chrono::microseconds clear_timeout_;
  std::deque<Task<T>> tasks_;
  std::deque<TaskCleared> states_;
};

#endif //__ASYNC_TASK_HANDLER_HPP