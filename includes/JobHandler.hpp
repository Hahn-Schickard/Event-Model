#ifndef __MULTITHREADING_JOBS_HANDLER_HPP
#define __MULTITHREADING_JOBS_HANDLER_HPP

#include "Stoppable.hpp"

#include <chrono>
#include <future>
#include <list>
#include <mutex>

#include "LoggerRepository.hpp"

struct JobHandler : public Stoppable {
  using ExceptionHandler = std::function<void(std::exception_ptr)>;

  JobHandler(ExceptionHandler handler,
             std::chrono::microseconds timeout = std::chrono::microseconds(10))
      : Stoppable(), handler_(handler), clear_timeout_(timeout) {
    logger_ = HaSLL::LoggerRepository::getInstance().registerLoger(
        "JobHandler" + std::to_string(instance_count_));
    ++instance_count_;
  }

  void add(std::future<void> &&job, std::string job_info) {
    std::lock_guard expansion_lock(
        jobs_mutex_); // lock it so cleaner does not un erase something
    jobs_.push_back(std::make_pair(std::move(job), job_info));
    logger_->log(HaSLL::SeverityLevel::DEBUG,
                 "Got a new job: {}. Current Job count: {}", job_info,
                 jobs_.size());
  }

  template <typename Job, typename... Args>
  void emplace(Job &&job, Args &&... args) {
    std::lock_guard expansion_lock(
        jobs_mutex_); // lock it so cleaner does not un erase something
    jobs_.emplace_back(std::forward<Job>(job), std::forward<Args>(args)...);
  }

private:
  void tryClean() {
    // remove a job, if it completed within the alloted time slot
    jobs_.remove_if([&](auto &it) {
      if (it.first.wait_for(clear_timeout_) == std::future_status::ready) {
        // lock it so notify, does not expand vector size, moving the end
        // iterator position
        std::lock_guard deletion_lock(jobs_mutex_);
        try {
          it.first.get(); // cleanup the allocated memory
          logger_->log(HaSLL::SeverityLevel::DEBUG,
                       "Cleared job: {} in tryClean() call", it.second);
        } catch (std::exception &ex) {
          handler_(std::current_exception());
          logger_->log(
              HaSLL::SeverityLevel::DEBUG,
              "Cleared an exception {} from job: {} in tryClean() call",
              ex.what(), it.second);
        }
        return true;
      } else {
        return false;
      }
    });
  }

  void clean() {
    for (auto it = jobs_.begin(); it != jobs_.end();) {
      try {
        it->first.get();
        logger_->log(HaSLL::SeverityLevel::DEBUG,
                     "Cleared job: {} in clean() call", it->second);
      } catch (std::exception &ex) {
        handler_(std::current_exception());
        logger_->log(HaSLL::SeverityLevel::DEBUG,
                     "Cleared an exception {} from job: {} in tryClean() call",
                     ex.what(), it->second);
      }
      it = jobs_.erase(it);
      logger_->log(HaSLL::SeverityLevel::DEBUG, "Current jobs size is: {}",
                   jobs_.size());
    }
  }

  virtual void run() override {
    while (!stopRequested()) {
      // maybe wait for a conditional_variable?
      if (jobs_.empty()) {
        std::this_thread::sleep_for(clear_timeout_);
      } else {
        tryClean();
      }
    }
    {
      std::lock_guard reject_jobs(jobs_mutex_);
      clean();
    }
  }

  ExceptionHandler handler_;
  std::chrono::microseconds clear_timeout_;
  std::list<std::pair<std::future<void>, std::string>> jobs_;
  std::mutex jobs_mutex_;
  static size_t instance_count_;
  std::shared_ptr<HaSLL::Logger> logger_;
};

size_t JobHandler::instance_count_ = 0;

using JobHandlerPtr = std::shared_ptr<JobHandler>;

#endif //__MULTITHREADING_JOBS_HANDLER_HPP