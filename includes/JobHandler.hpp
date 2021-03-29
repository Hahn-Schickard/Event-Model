#ifndef __JOBS_HANDLER_HPP
#define __JOBS_HANDLER_HPP

#ifdef MULTITHREADED

#include "Stoppable.hpp"
#include "Threadsafe_Containers/Queue.hpp"

#include <chrono>
#include <deque>
#include <future>
#include <thread>

struct JobHandler : public Stoppable {
  JobHandler(std::chrono::microseconds timeout = std::chrono::microseconds(10))
      : Stoppable(), clear_timeout_(timeout) {}

  void add(std::thread &&job) { jobs_.push(std::move(job)); }

private:
  void tryCleanStates() {
    for (auto state = states_.begin(); state < states_.end(); state++) {
      auto status = state->wait_for(clear_timeout_);
      if (status == std::future_status::ready) {
        states_.erase(state);
      }
    }
  }

  void tryClean() {
    if (auto job = jobs_.try_pop()) {
      auto state = std::async(
          std::launch::async, // this lauches a seperate thread to wait for
                              // initial thread to join, not the most memory
                              // efficient implementation, but I have no other
                              // solution in C++17 since there is no
                              // std::future::get_for(std::chrono::duration). It
                              // might be possible to implement such behaviour
                              // with coroutines in C++20, when it becomes
                              // available.
          [](std::unique_ptr<std::thread> _job) { _job->join(); },
          std::move(job));
      auto status = state.wait_for(clear_timeout_);
      if (status != std::future_status::ready) {
        states_.push_back(std::move(state));
      }
    }
    tryCleanStates();
  }

  void clean() {
    while (!jobs_.empty()) {
      tryClean();
    }

    for (auto state = states_.begin(); state < states_.end(); state++) {
      state->get(); // this will block until job is completed which has the
                    // potential to never happen, however std::future has no
                    // mechanism to cancel an async call
      states_.erase(state);
    }
  }

  virtual void run() override {
    while (!stopRequested()) {
      tryClean();
    }
    clean();
  }

  std::chrono::microseconds clear_timeout_;
  Threadsafe::Queue<std::thread> jobs_;
  std::deque<std::future<void>> states_;
};

#endif

#endif //__JOBS_HANDLER_HPP