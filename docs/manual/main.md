# Event Model Pattern
## Brief description

Provides a generic, header only event consumer-producer pattern implementation for both synchronous and asynchronous Event generators.

## Features

* Header-only library implementation;
* Templated virtual base classes, allowing for vast flexibility;
* Thread-safe asynchronous event generator;
* Ability to easily expand `EventSource` and `EventListener` functionality by using Decorator Pattern.

## Usage

First, lets create an event source, which generates events. To do so we need to inherit from the base `Event_Model::EventSource` for synchronous event despatching and `Event_Model::AsyncEventSource` for asynchronous event dispatching. For this example, we will use synchronous dispatcher and`std::string` as an EventType, however you can use whatever you want, since it is always packages as a `std::shared_ptr`
### StringBroadcaster.hpp

```cpp
#include "Event_Model/EventSource.hpp"

#include <string>

struct StringBroadcaster : Event_Model::EventSource<std::string> {
  StringBroadcaster() : EventSource() {}

  void broadcast(std::string message) {
    notify(std::make_shared<std::string>(message));
  }
};
```

Once we have an event source, lets build a listiner. To do so, we inherit from `Event_Model::EventListenerInterface`. Make sure your event type matches the EventSource!

### StringListener.hpp
```cpp
#include "Event_Model/EventListenerInterface.hpp"
#include <string>

#include <iostream>

struct StringListener : Event_Model::EventListenerInterface<std::string> {
  StringListener(EventSourceInterfacePtr<std::string> event_source)
      : EventListenerInterface(event_source) {}

  void handleEvent(std::shared_ptr<string> message) override {
      std::cout << "Received a message: " << *message << std::endl;
  }
};
```

Now that we have both a Source and a Listener, lets tie them both together!

### main.cpp
```cpp
#include "StringListener.hpp"
#include "StringBroadcaster.hpp"

int main(){
    auto boradcaster = std::make_shared<StringBroadcaster>();
    auto listener = std::make_shared<StringListener>(boradcaster);

    boradcaster->broadcast("Hello World!");

    return 0;
}
```