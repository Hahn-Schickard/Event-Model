# OOP usage

If you want, you can customize how the **Source** class dispatches **Event** notifications and how the **Listener** class processes them by using Object Orientated Programming principles

## Custom Source

To customize the **Source** class, you can use the inheritance principle. 

```cpp
// CustomSource.hpp
#include <Event_Model/Source.hpp>
#include <string>

struct CustomSource : public Event_Model::Source<std::string> {
  CustomSource(const std::string& name) : name_(name) {}

  // You MUST override the virtual dtor for correct deallocation
  ~CustomSource() override = default;

  // You can define custom notifiers
  void say(const std::string& msg) { make_notify(name_ + " says: " + msg); }

private:
  std::string name_;
};

using CustomSourcePtr = std::shared_ptr<CustomSource>;
```

If you want to avoid relying on inheritance, you could use the composition principle instead. 

```cpp
//SourceComposer.hpp

#include <Event_Model/Source.hpp>
#include <string>

struct SourceComposer {
  SourceComposer(const std::string& name)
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

## Custom Listener

```cpp
// CustomListener.hpp
#include "CustomSource.hpp"

#include <Event_Model/ListenerBuilder.hpp>
#include <iostream>

struct CustomListener {
  // You can create an alias for the Event value type
  using EventPtr = Event_Model::Listener<std::string>::EventPtr;

  // You can use the CustomSource class to limit CustomListener, so it
  // can not accidentally subscribe to generic Sources
  CustomListener(CustomSourcePtr source) {
    // Since concrete listener implementation is not exposed, you need to 
    // use composition instead of inheritance
    listener_ = Event_Model::makeListener<std::string>(
        [this](const EventPtr& event) { this->handleEvent(event); },
        [this](const std::exception_ptr& ex) { this->handleException(ex); },
        std::move(source));
  }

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

## Putting it together

```cpp
#include "CustomListener.hpp"

int main() {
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

  return 0;
}
```