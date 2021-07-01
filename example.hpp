#include <chrono>
#include <future>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace std;

struct Test {

  size_t attach(string content) {
    last_id++;
    auto location = last_id;
    listeners_.emplace(location, content);
    return location;
  }

  void detach(size_t identifier) {
    auto it = listeners_.find(identifier);
    if (it != listeners_.end()) {
      listeners_mutex_.lock();
      listeners_.erase(it);
      listeners_mutex_.unlock();
    }
  }

  void notify() {
    bool exit_loop = false;
    auto it = listeners_.begin();
    do {
      listeners_mutex_.lock();
      if (it != listeners_.end()) {
        auto content = it->second;
        it++;
        listeners_mutex_.unlock();

        auto executor = thread(
            [](string _content) {
              this_thread::sleep_for(5ms);
              cout << _content << endl;
              this_thread::sleep_for(5ms);
            },
            content);
        executor.detach();
      } else {
        listeners_mutex_.unlock();
        exit_loop = true;
      }
    } while (!exit_loop);
  }

private:
  mutex listeners_mutex_;
  unordered_map<size_t, string> listeners_;
  size_t last_id = 0;
};

int main() {
  Test test = Test();
  vector<size_t> identifiers;

  identifiers.push_back(test.attach("Hello"));
  identifiers.push_back(test.attach("World!"));
  identifiers.push_back(test.attach("It"));
  identifiers.push_back(test.attach("is"));
  identifiers.push_back(test.attach("a"));
  identifiers.push_back(test.attach("nice"));
  identifiers.push_back(test.attach("day!"));

  promise<void> exitSignal;
  auto printer = thread(
      [&test](future<void> exitFuture) {
        while (exitFuture.wait_for(chrono::milliseconds(0)) ==
               future_status::timeout) {
          test.notify();
        }
      },
      move(exitSignal.get_future()));

  auto cleaner = thread(
      [&test, &identifiers](promise<void> exitSignal) {
        for (auto identifier : identifiers) {
          test.detach(identifier);
          this_thread::sleep_for(10ms);
        }
        exitSignal.set_value();
      },
      move(exitSignal));

  cleaner.join();
  printer.join();

  return 0;
}
