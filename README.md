[![pipeline status](https://git.hahn-schickard.de/hahn-schickard/software-sollutions/application-engineering/internal/cpp-projects/event-model/badges/master/pipeline.svg)](https://git.hahn-schickard.de/hahn-schickard/software-sollutions/application-engineering/internal/cpp-projects/event-model/-/commits/master)
[![coverage report](https://git.hahn-schickard.de/hahn-schickard/software-sollutions/application-engineering/internal/cpp-projects/event-model/badges/master/coverage.svg)](https://git.hahn-schickard.de/hahn-schickard/software-sollutions/application-engineering/internal/cpp-projects/event-model/-/commits/master)



<img src="docs/code_documentation/vendor-logo.png" alt="" width="200"/>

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

  void broadcast(std::string message) { notify(std::make_shared<std::string>(message)); }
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

## Configuring
By default, library is build with threads dependnecy. If you do not need asynchronous Event generators, or can not use std::threads library, disable it via conna in `conanfile.txt` in `[options]` section disable **Multithreading** option, like so: 

```text
[options]
Event_Model:Multithreading=False
```

### Required

* cmake - build system generator
* python3 - used by utilities
* conan - dependnecy handler, see [SSO Wiki](https://ssowiki.hsg.privat/en/Softwareentwicklung/Cpp/Conan_Package_Manager) for installation

### Optional

* clang-format - to use formating tools
* clang-tidy - to use static code analysis
* doxygen - to generate documentation from code

## Visual Studio Code Support

### Recomended Plugins:
* [C/C++](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools)  - provides linking to inellisense and code debuggers
* [C++ Intellisense](https://marketplace.visualstudio.com/items?itemName=austin.code-gnu-global) - provides code highlithing and quick navigation
* [CMake Tools](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cmake-tools) - provides CMake highlithing, configruing, building
* [Clang-Format](https://marketplace.visualstudio.com/items?itemName=xaver.clang-format) - provides code formating
* [Test Explorer UI](https://marketplace.visualstudio.com/items?itemName=hbenl.vscode-test-explorer) - provides test runner integration
* [C++ TestMate](https://marketplace.visualstudio.com/items?itemName=matepek.vscode-catch2-test-adapter) - provides google-test framework adapter for Test Explorer UI
