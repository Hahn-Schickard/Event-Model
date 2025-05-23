# Introduction

In this chapter we will go other and example of a basic setup. For more compliacted setup, see `runner/main.cpp`

## Defining an Event Type
All of the classes are templated, so you can define any event type, as long as it is consrtuctable with `std::shared_ptr`

## Defining an Event Source
First, lets create an event source, which generates events. To do so we need to inherit from the base `Event_Model::EventSource` for synchronous event despatching and `Event_Model::AsyncEventSource` for asynchronous event dispatching. For this example, we will use synchronous dispatcher and`std::string` as an EventType.
### StringBroadcaster.hpp
```cpp
#include "Event_Model/EventSource.hpp"

#include <string>

struct StringBroadcaster : Event_Model::EventSource<std::string> {
  StringBroadcaster() : EventSource() {}

  void broadcast(std::string message) { notify(std::make_shared<std::string>(message)); }
};
```


## Defining an Event Listener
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
