# Advanced usage

## Customizing the Source

The simples customization you can do for the `Source` class is to add the `FirstConnection` and the `LastDisconnection` callbacks, which will let you know when to start and stop sending the notifications to the attached `Listener` instances. This can help reduce resources usage, by letting you control your notification generation process. This can be done by simply providing the `FirstConnection` and the `LastDisconnection` callbacks to the `Source` class constructor.

```cpp
// CustomSource.hpp
#include <Event_Model/Source.hpp>
#include <string>

void startNotifying(){
 // start your process task
 // for example read a line from text file or start receiving notifications
}

void stopNotifying(){
 // stop your process task
 // for example stop reading lines from text file or stop receiving notifications
}

auto source = std::make_shared<Event_Model::Source<std::string>>(&startNotifying, &stopNotifying);

auto start_only_source = std::make_shared<Event_Model::Source<std::string>>(&startNotifying);

auto stop_only_source = std::make_shared<Event_Model::Source<std::string>>(nullptr, &stopNotifying);
```

## Customized Source Implementation

If you want to, you can customize how the **Source** class dispatches **Event** notifications and how the **Listener** class processes them by using Object Orientated Programming principles

### Custom Source

To customize the **Source** class, you can use the inheritance principle. 

```cpp
// CustomSource.hpp
#include <Event_Model/Source.hpp>
#include <string>

struct CustomSource : public Event_Model::Source<std::string> {
  CustomSource(const std::string& name) : CustomSource(name, nullptr, nullptr) {}

  // You can also use `FirstConnection` and `LastDisconnection` callbacks
  CustomSource(const std::string& name, 
    const Event_Model::FirstConnection& on_first_connection, 
    const Event_Model::LastDisconnection& on_last_disconnection) 
    : Event_Model::Source<std::string>(on_first_connection, on_last_disconnection), name_(name) {}

  // You MUST override the virtual dtor for correct deallocation
  ~CustomSource() override = default;

  // You can define custom notifiers
  void say(const std::string& msg) { make_notify(name_ + " says: " + msg); }

private:
  std::string name_;
};

using CustomSourcePtr = std::shared_ptr<CustomSource>;
```

Take note, when expanding the **Source** class functionality, you **MUST** inherit from `Event_Model::Source`, **NOT** the `Event_Model::SourceInterface`! The `Event_Model::SourceInterface` is meant to be used when you are implementing a new **Source** from scratch. If you inherit from the `Event_Model::SourceInterface` class, you **MUST** implement the `Event_Model::SourceInterface::subscribe(Callback&&)` and `Event_Model::SourceInterface::notify(const EventPtr&)` methods.

If you want to avoid relying on inheritance, you could use the composition principle instead. 

```cpp
//SourceComposer.hpp
#include <Event_Model/Source.hpp>
#include <string>

struct SourceComposer {
  SourceComposer(const std::string& name)
      // you can use `FirstConnection` and `LastDisconnection` callbacks here as well
      : source_(std::make_shared<Event_Model::Source<std::string>>()),
        name_(name) {}

  // You can still define custom notifiers
  void say(const std::string& msg) {
    source_->make_notify(name_ + " says: " + msg);
  }

  // But you will need to define a getter method for the SourcePtr or
  // SourceInterfacePtr
  Event_Model::SourceInterfacePtr<std::string> getSource() { return source_; }

private:
  Event_Model::SourcePtr<std::string> source_;
  std::string name_;
};
```

### Custom Listener

To customize the listener, you **CAN ONY** use the composition principle. This is because the concrete implementation of the **Listener** class is not exposed. The exported Event_Model::Listener does not call the `Event_Model::SourceInterface::subscribe()` method, it only provides the thread-safe callback handler implementation. The `Event_Model::SourceInterface::subscribe()` method is called in either the Event_Model::details::SimpleListener or the Event_Model::details::AsyncListener classes, based on the chosen operation mode.

```cpp
// CustomListener.hpp
#include "CustomSource.hpp"
#include "SourceComposer.hpp"

#include <Event_Model/ListenerFactory.hpp>
#include <iostream>

struct CustomListener {
  // You can create an alias for the Event value type
  using EventPtr = Event_Model::Listener<std::string>::EventPtr;

  // You can define a ctor that accepts any Event_Model::SourceInterface
  // implementation with the correct template argument, take note,
  // Event_Model::makeListener() will throw the
  // Event_Model::SourceNotInstantiated exception if
  // Event_Model::SourceInterfacePtr is empty
  explicit CustomListener(
      const Event_Model::SourceInterfacePtr<std::string>& source) {
    // Since concrete listener implementation is not exposed, you need to
    // use composition instead of inheritance
    listener_ = Event_Model::makeListener<std::string>(
        [this](const EventPtr& event) { this->handleEvent(event); },
        [this](const std::exception_ptr& ex) { this->handleException(ex); },
        source);
  }

  // You can use the CustomSource class to limit CustomListener, so it
  // can not accidentally subscribe to generic Sources
  explicit CustomListener(const CustomSourcePtr& source)
      // std::dynamic_pointer_cast is used to reduce code duplication here, in
      // real scenarios, you probably won't be defining the
      // CustomListener(Event_Model::SourceInterfacePtr) ctor
      : CustomListener(std::dynamic_pointer_cast<
            Event_Model::SourceInterface<std::string>>(source)) {}

private:
  // You can define the listener callback inside the CustomListener class
  void handleEvent(const std::shared_ptr<std::string>& msg) {
    std::cout << *msg << std::endl;
  }

  // you can define the exception handler in the class as well, just keep
  // in mind, that exceptions are thrown from your handleEvent()
  // implementation only. You wont catch exceptions from other listeners,
  // if that is what you desire, you need to define a shared exception
  // handler
  void handleException(const std::exception_ptr& ex) {
    try {
      if (ex) {
        std::rethrow_exception(ex);
      }
    } catch (const std::exception& e) {
      std::cerr << "Exception: " << e.what() << std::endl;
    }
  }

  Event_Model::ListenerPtr<std::string> listener_;
};
```

### Putting it together

```cpp
#include "CustomListener.hpp"
// Include the ThreadPool.hpp header if you are using multithreaded operation mode
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
#include <Event_Model/ThreadPool.hpp>
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4

int main() {
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  // Setup the thread-pool manager if you are using multithreaded operation mode
  Simple_Thread_Pool::Manager::initialise();
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4

  // create custom source and listener instances
  auto source = std::make_shared<CustomSource>("Bob");
  auto listener = std::make_shared<CustomListener>(source);

  // use custom notifier
  source->say("Hello World!");

  // use standard notifier
  source->make_notify("Goodbye everyone!");

  // destroying custom source before the listener, does not invalidate the
  // listener
  source.reset();
  listener.reset();

  {
    // When using composition, you don't need to create a smart_ptr
    // (you can, if you want to, thought)
    auto composed_source = SourceComposer("Composed source");

    // Creating a listener is almost the same as before, just use the
    // getSource() method to obtain the Event_Model::SourceInterfacePtr instead
    // of passing it yourself
    listener = std::make_shared<CustomListener>(composed_source.getSource());

    // You can only use the custom notifier
    composed_source.say("Hello Galaxy!");

    listener.reset();

    // composed_source goes out of scope and get destroyed
  }

#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  // Teardown the thread-pool manager if you are using multithreaded operation
  // mode
  Simple_Thread_Pool::Manager::terminate();
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  return 0;
}
```

## Your own Source implementation

If you want to, you can also provide your own source implementation, however doing so removes any thread and memory safety guarantees this library provides for the event dispatching. This can be done by passing a `Event_Model::Listener::Connector` callable to the `Event_Model::makeListener()` factory function. This function is primally meant to fully decouple and hide the concrete `Event_Model::SourceInterface` implementation from the Listeners, however it also allows you to pass your own source implementation. 

### Fully custom source

To create your own **Source** implementation, all you need is to provide your custom `Event_Model::Connection` implementation and a callable that matches `Event_Model::Listener::Connector` signature.

```cpp
// FullyCustomSource.hpp
#include <Event_Model/Listener.hpp> // required for Event_Model::Listener<Event>::Callback typename

#include <memory>
#include <string>
#include <vector>

// Fully custom source implementation, no need to use Source.hpp or
// SourceInterface.hpp
// Take note, this example has no thread-safety mechanisms
struct FullyCustomSource {
  // For simplicities sake, we will fully instantiate the template argument
  using Callback = Event_Model::Listener<std::string>::Callback;

  // Define the subscription method, you can use subscribe instead of attach as
  // a method name, it's just done this way to showcase that this implementation
  // is fully decoupled from Event_Model::SourceInterface and
  // Event_Model::Source
  Event_Model::ConnectionPtr attach(const Callback& callback) {
    auto connection = std::make_shared<CustomCallable>(callback);
    connections_.emplace_back(connection);
  }

  // Define the notification dispatch mechanism, same as before, you can use
  // notify instead of dispatch as a method name, it's just done this way to
  // showcase that this implementation is fully decoupled from
  // Event_Model::SourceInterface and Event_Model::Source
  void dispatch(const std::string& notification) {
    auto value = std::make_shared<std::string>(notification);
    for (auto it = connections_.begin(); it != connections_.end();) {
      // Try to lock in a connection
      if (auto connection = it->lock()) {
        // Send a notification if successful
        connection->call(value);
        ++it; // get next listener connection
      } else {
        // Delete the listener connection, if lock failed (connection no longer
        // exists)
        it = connections_.erase(it);
      }
    }
  }

private:
  // Define a custom callable wrapper, this will be used to track connection
  // lifetime and allow the CustomSource to notify the listener
  struct CustomCallable : public Event_Model::Connection {
    CustomCallable(const Callback& callback) : callback_(callback) {}

    void call(const std::shared_ptr<std::string>& value) { callback_(value); }

  private:
    Callback callback_;
  };

  using WeakConnectionPtr = std::weak_ptr<CustomCallable>;

  // Store the connections as weak_ptr instances to delegate connection lifetime
  // management to the caller
  std::vector<WeakConnectionPtr> connections_;
};
```

### Putting it together

```cpp
#include "FullyCustomSource.hpp"

// Same as in basic usage, include the lister factory to build the concrete listeners
#include <Event_Model/ListenerFactory.hpp>

#include <exception>
#include <iostream>

// Same as in basic usage, define the listener callable as a free function
void handleException(const std::exception_ptr& ex) {
  try {
    if (ex) {
      std::rethrow_exception(ex);
    }
  } catch (const std::exception& e) {
    std::cerr << "Exception: " << e.what() << std::endl;
  }
}

// Same as in basic usage, define the listener callable as a free function
void handleEvent(const std::shared_ptr<std::string>& msg) {
  std::cout << *msg << std::endl;
}

int main() {
  auto custom_source = FullyCustomSource(); // instantiate your custom source

  // Create a connector callable, does not have to be a lambda, you can use
  // std::bind or a free function with access to your custom source instance
  auto connector = [&custom_source](const FullyCustomSource::Callback& callback) {
    return custom_source.attach(callback);
  };

  // Create your listeners as in basic usage, just pass the connector, instead of 
  // the source
  // Take note, listeners still get thread and memory safety guarantees from 
  // this library. All you need to worry about is your custom source implementation
  auto listener = Event_Model::makeListener<std::string>(
      &handleEvent, &handleException, connector);

  // Use your custom mechanism for dispatching event notifications
  custom_source.dispatch("Hello world");

  // As in basic usage, destroy the listener connection ptr to stop received
  // notifications for this particular listener
  listener.reset();

  // As in basic usage, if there are no listeners, no one will receive your
  // messages
  custom_source.dispatch("In space, no one can hear you scream");

  return 0;
}
```
