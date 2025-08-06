# Basic usage

If you just need to dispatch events, without any logic or multithreading capabilities, you can use the `Event_Model::Source<Event>` class as is.

```cpp
//main.cpp
#include <Event_Model/ListenerBuilder.hpp>
#include <Event_Model/Source.hpp>
// Include the ThreadPool.hpp header if you are using multithreaded operation mode
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
#include <Event_Model/ThreadPool.hpp>
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4

#include <iostream>
#include <string>

// Define the listener callable as a free function
void handleEvent(const std::shared_ptr<std::string>& msg) {
  std::cout << *msg << std::endl;
}

// Define a shared exception handler
void handleException(const std::exception_ptr& ex) {
  try {
    if (ex) {
      std::rethrow_exception(ex);
    }
  } catch (const std::exception& e) {
    std::cerr << "Exception: " << e.what() << std::endl;
  }
}

int main() {
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  // Setup the thread-pool manager if you are using multithreaded operation mode
  Simple_Thread_Pool::Manager::initialise();
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  // First, create the source object, since it is required for listener creation
  auto source = std::make_shared<Event_Model::Source<std::string>>();

  // Then, create event listeners as needed 
  // You can pass free functions to process your event
  auto listener_a = Event_Model::makeListener<std::string>(
      &handleEvent, &handleException, source);

  // Or you can pass Callable objects, like lambdas
  auto listener_b = Event_Model::makeListener<std::string>(
      // You can suppress the event value if you don't need to process it
      [](const std::shared_ptr<std::string>&) {
        // You can safely throw exceptions, since they will be handled by your
        // handleException() function
        throw std::runtime_error("I don't want to listen!");
      },
      &handleException, source);

  // To dispatch events to all registered listeners, use the notify() method
  source->notify(std::make_shared<std::string>("Hello World!"));

  // Unsubscribing is done via destruction
  // Take note, this will wait until the last event, that was received before 
  // the destruction call, has been processed
  listener_b.reset();

  // You can use a helper method to create EventPtr instances
  source->make_notify("I am still sending!");

  // This listener will process more events than listener_b
  listener_a.reset();

  // You can still send notifications, even if no one is listening
  source->make_notify("No ones is listening");

#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  // Teardown the thread-pool manager if you are using multithreaded operation
  // mode
  Simple_Thread_Pool::Manager::terminate();
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4

  return 0;
}
```
