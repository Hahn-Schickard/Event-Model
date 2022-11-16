#include "Event_Model/AsyncEventSource.hpp"
#include "Event_Model/EventListenerInterface.hpp"

#include <chrono>
#include <functional>
#include <iostream>
#include <thread>

using namespace std;
using namespace Event_Model;

enum class PersonEventType { REGISTERED, DEREGISTERED };

class PersonEvent {
  std::string name;
  PersonEventType event;

public:
  PersonEvent(std::string person_name, PersonEventType event_type)
      : name(move(person_name)), event(event_type) {}

  bool operator==(const PersonEvent& comparison) {
    if (name == comparison.name && event == comparison.event)
      return true;
    else
      return false;
  }

  const std::string& getName() const { return name; }
  PersonEventType getEventType() const { return event; }
};

void handleException(exception_ptr ex) {
  try {
    if (ex) {
      rethrow_exception(ex);
    }
  } catch (const exception& e) {
    cout << e.what() << endl;
  }
}

struct Vestibule : AsyncEventSource<PersonEvent> {
  Vestibule() : AsyncEventSource(bind(&handleException, placeholders::_1)) {}

  void registerPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::REGISTERED));
  }
  void deregisterPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::DEREGISTERED));
  }
};

class EventListenerFake : EventListenerInterface<PersonEvent> {

public:
  EventListenerFake(shared_ptr<Vestibule> event_source)
      : EventListenerInterface(event_source) {}

  void handleEvent(shared_ptr<PersonEvent> event) override {
    auto thread_id = this_thread::get_id();
    cout << "In thread: " << hex << thread_id;
    cout << " Received event: " << event->getName() << endl;
  }
};

int main() {
  try {
    auto vestibule = make_shared<Vestibule>();
    auto freiburg_booth = make_shared<EventListenerFake>(vestibule);
    auto pozdam_booth = make_shared<EventListenerFake>(vestibule);

    vestibule->registerPerson("Steve");
    this_thread::sleep_for(10ms);
  } catch (exception& ex) {
    cerr << "Caught an unhandled exception: " << ex.what() << endl;
    cerr << "Integration test failed." << endl;
    return EXIT_FAILURE;
  }
  cout << "Integration test successful." << endl;
  return EXIT_SUCCESS;
}
