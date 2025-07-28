#include <Event_Model/ListenerBuilder.hpp>
#include <Event_Model/Source.hpp>

#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
#include "Event_Model/ThreadPool.hpp"
#endif

#include <iostream>
#include <mutex>

using namespace std;
using namespace Event_Model;

void handleException(const exception_ptr& ex);
void printer(const string& msg);

struct Printer {
  using EventPtr = Listener<string>::EventPtr;

  Printer(SourcePtr<string> source)
      : listener_(makeListener<string>(
            [this](const EventPtr& event) { return this->handleEvent(event); },
            &handleException, move(source), 20)) {
    printer("Created a listener");
  }

private:
  void handleEvent(const EventPtr& msg) {
    printer("Listener: " + *msg);
#ifdef MULTITHREADED
    throw runtime_error("Concurent handleEvent(const ValuePtr&) "
                        "implementations can throw exceptions!");
#endif
  }

  ListenerPtr<string> listener_;
};

int main() {
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  Simple_Thread_Pool::Manager::initialise();
#endif
  try {
    auto source = make_shared<Source<string>>();

    {
      auto listener = make_shared<Printer>(source);
      source->notify(make_shared<string>("Hello World!"));
      #ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
        source->make_notify("Testing multi-threaded usecase!");
        #ifdef __EVENT_MODEL_PRIORITY_QUEUE_CXX_17_7ADD
        source->make_notify("Testing priority-listener usecase!");
        #endif
      #else
        source->make_notify("Testing single-threaded usecase!");
      #endif      
    }

    cout << "All listeners notified" << endl;
  } catch (const exception& ex) {
    cerr << "Caught an unhandled exception: " << ex.what() << endl;
    cerr << "Integration test failed." << endl;
    return EXIT_FAILURE;
  }
  cout << "Integration test successful." << endl;

#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  Simple_Thread_Pool::Manager::terminate();
#endif
  return EXIT_SUCCESS;
}

mutex cout_mx;

void printer(const string& msg) {
  unique_lock lock(cout_mx);
  cout << msg << endl;
}

mutex cerr_mx;

void handleException(const exception_ptr& ex) {
  try {
    if (ex) {
      rethrow_exception(ex);
    }
  } catch (const exception& e) {
    unique_lock lock(cerr_mx);
    cerr << "Exception: " << e.what() << endl;
  }
}
