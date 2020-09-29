#include "Event_Model.hpp"

#include <iostream>
#include <string>

using namespace std;
using namespace Event_Model;

enum class PersonEventType { REGISTERED, DEREGISTERED };

string toString(PersonEventType event_type) {
  switch (event_type) {
  case PersonEventType::REGISTERED: {
    return "Registered";
  }
  case PersonEventType::DEREGISTERED: {
    return "Deregistered";
  }
  default: { return "I dont know, please send help!"; }
  }
}

class PersonEvent {
  string name;
  PersonEventType event;

public:
  PersonEvent(string person_name, PersonEventType event_type)
      : name(move(person_name)), event(event_type) {}

  bool operator==(const PersonEvent &comparison) {
    if (name == comparison.name && event == comparison.event)
      return true;
    else
      return false;
  }

  const string &getName() const { return name; }
  PersonEventType getEventType() const { return event; }
};

class RegistrationTable : public EventSource<PersonEvent> {
public:
  void registerPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::REGISTERED));
  }
  void deregisterPerson(string name) {
    notify(make_shared<PersonEvent>(name, PersonEventType::DEREGISTERED));
  }
};

class ConventionBooth : public EventListener<PersonEvent> {
public:
  ConventionBooth(shared_ptr<RegistrationTable> table) : EventListener(table) {}

  void handleEvent(shared_ptr<PersonEvent> event) override {
    cout << event->getName() << " " << toString(event->getEventType()) << endl;
  }
};

int main() {
  auto table = make_shared<RegistrationTable>();
  auto booth = make_shared<ConventionBooth>(table);

  table->registerPerson("Dovydas");
  table->deregisterPerson("Dovydas");

  exit(EXIT_SUCCESS);
}