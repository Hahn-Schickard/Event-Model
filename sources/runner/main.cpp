#include "AsyncEventSource.hpp"

#include <chrono>
#include <functional>
#include <iostream>

using namespace std;
using namespace Event_Model;

enum class LotteryEventType { WON, DISQUALIFIED };

class LotteryEvent {
  std::string name;
  LotteryEventType event;

public:
  LotteryEvent(std::string person_name, LotteryEventType event_type)
      : name(move(person_name)), event(event_type) {}

  bool operator==(const LotteryEvent &comparison) {
    if (name == comparison.name && event == comparison.event)
      return true;
    else
      return false;
  }

  const std::string &getName() const { return name; }
  LotteryEventType getEventType() const { return event; }
};

void handleException(const exception &ex) { cerr << ex.what() << endl; }

struct Lottery : public AsyncEventSource<LotteryEvent> {
  Lottery() : AsyncEventSource(bind(&handleException, placeholders::_1)) {}

  void announceWinner(std::string name) {
    cout << name << " has won the Lottery!" << endl;
    notify(make_shared<LotteryEvent>(name, LotteryEventType::WON));
  }

  void disqualify(std::string name) {
    cout << name << " has been disqualified for cheating." << endl;
    notify(make_shared<LotteryEvent>(name, LotteryEventType::DISQUALIFIED));
  }
};

class Player : public EventListener<LotteryEvent> {
protected:
  string name_;

public:
  Player(shared_ptr<Lottery> lottery, string name)
      : EventListener(lottery), name_(name) {}

  void handleEvent(shared_ptr<LotteryEvent> event) override {
    if (event->getName() == name_) {
      if (event->getEventType() == LotteryEventType::DISQUALIFIED) {
        cout << name_ << " : Why was I disqualified? The Lottery is fixed!"
             << endl;
      } else {
        cout << name_ << " : I WON! I CAN'T BELIEVE IT. I WON!" << endl;
      }
    } else if (event->getEventType() == LotteryEventType::DISQUALIFIED) {
      cout << name_ << " : How is it even possible to cheat?" << endl;
    } else {
      cout << name_ << " : Congratulations " << event->getName() << "!" << endl;
    }
  }
};

class Cheater : public Player {
public:
  Cheater(shared_ptr<Lottery> lottery, string name) : Player(lottery, name) {}

  void handleEvent(shared_ptr<LotteryEvent> event) override final {
    if (event->getName() == name_) {
      if (event->getEventType() == LotteryEventType::DISQUALIFIED) {
        cout << name_ << " : Dammit, I was cought...." << endl;
      } else {
        cout << name_ << " : Mwahahahahahaha" << endl;
      }
    } else if (event->getEventType() == LotteryEventType::DISQUALIFIED) {
      cout << name_ << " : Good ridance! Cheating is bad!" << endl;
    } else {
      cout << name_ << " : " << event->getName()
           << " surelly cheated. What a cheater!" << endl;
    }
  }
};

class DisinterestedPlayer : public Player {
public:
  DisinterestedPlayer(shared_ptr<Lottery> lottery, string name)
      : Player(lottery, name) {}

  void handleEvent(shared_ptr<LotteryEvent> event) override final {
    this_thread::sleep_for(chrono::milliseconds(100));
    if (event->getName() == name_) {
      if (event->getEventType() == LotteryEventType::DISQUALIFIED) {
        cout << name_ << " : Disqualified from what?" << endl;
      } else {
        cout << name_ << " : I won something?" << endl;
      }
    }
  }
};

class Animal : public Player {
public:
  Animal(shared_ptr<Lottery> lottery, string name) : Player(lottery, name) {}

  void handleEvent(shared_ptr<LotteryEvent> event) override final {
    if (event->getEventType() != LotteryEventType::DISQUALIFIED) {
      if (event->getName() == name_) {
        throw runtime_error("Wait, animals can enter and win lotteries?");
      }
    }
  }
};

int main() {
  auto eurojackpot = make_shared<Lottery>();
  auto tod = make_shared<DisinterestedPlayer>(eurojackpot, "Tod");
  auto calus = make_shared<DisinterestedPlayer>(eurojackpot, "Calus");
  auto darius = make_shared<Player>(eurojackpot, "Darius");
  auto rob = make_shared<Cheater>(eurojackpot, "Rob");
  auto steal = make_shared<Cheater>(eurojackpot, "Steal");
  auto bob = make_shared<Player>(eurojackpot, "Bob");

  eurojackpot->disqualify("Rob");
  eurojackpot->disqualify("Calus");
  eurojackpot->disqualify("Darius");
  eurojackpot->announceWinner("Tod");

  auto nonsense_lottery = make_shared<Lottery>();
  auto dovydas = make_shared<DisinterestedPlayer>(nonsense_lottery, "Dovydas");
  auto cheetah = make_shared<Animal>(nonsense_lottery, "Cheetah");

  nonsense_lottery->announceWinner("Cheetah");

  return EXIT_SUCCESS;
}