#ifndef __JOBS_HANDLER_HPP
#define __JOBS_HANDLER_HPP

#ifdef MULTITHREADED

#include "Stoppable.hpp"
#include "Threadsafe_Containers/Queue.hpp"

#include <queue>
#include <thread>

struct JobHandler : public Stoppable {
  JobHandler() : Stoppable() {}

  void add(std::thread &&job) { jobs_.push(std::move(job)); }

private:
  void tryClean() {
    if (auto job = jobs_.try_pop()) {
      job->join();
    }
  }

  void clean() {
    while (!jobs_.empty()) {
      tryClean();
    }
  }

  virtual void run() override {
    while (!stopRequested()) {
      tryClean();
    }
    clean();
  }

  Threadsafe::Queue<std::thread> jobs_;
};

#endif

#endif //__JOBS_HANDLER_HPP