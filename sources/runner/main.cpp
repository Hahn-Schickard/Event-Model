#include "AsyncEventSource.hpp"
#include "EventListenerInterface.hpp"

#include <chrono>
#include <functional>
#include <iostream>

using namespace std;
using namespace Event_Model;

enum class LotteryEventType { WON, DISQUALIFIED };

class LotteryEvent {
  string name;
  LotteryEventType event;

public:
  LotteryEvent(string person_name, LotteryEventType event_type)
      : name(move(person_name)), event(event_type) {}

  const string &getName() const { return name; }
  LotteryEventType getEventType() const { return event; }
};

void handleException(const exception &ex) { cerr << ex.what() << endl; }

struct Lottery : public AsyncEventSource<LotteryEvent> {
  string winner_ = string();

  Lottery() : AsyncEventSource(bind(&handleException, placeholders::_1)) {
    cout << "~~~~~~~~~~~~ A New Lottery Has Started! ~~~~~~~~~~~~" << endl;
  }

  ~Lottery() {
    cout << "~~~~~~~~~~~~ The Lottery Has Ended! ~~~~~~~~~~~~" << endl;
    announceWinner();
  }

  void setWinner(string name) { winner_ = name; }

  void disqualify(string name) {
    cout << name << " has been disqualified for cheating." << endl;
    notify(make_shared<LotteryEvent>(name, LotteryEventType::DISQUALIFIED));
  }

private:
  void announceWinner() {
    if (!winner_.empty()) {
      cout << winner_ << " has won the Lottery! Congratulations!" << endl;
      notify(make_shared<LotteryEvent>(winner_, LotteryEventType::WON));
      cout << "All participants have been notified!" << endl;
    } else {
      cout << "No one has won this Lottery. The Prize is still unclaimed for "
              "the next Lottery!"
           << endl;
    }
  }
};

class Player : public EventListenerInterface<LotteryEvent> {
protected:
  string name_;

public:
  Player(GenericEventSourcePtr<LotteryEvent> lottery, string name)
      : EventListenerInterface(lottery), name_(name) {
    cout << name_ << " : I am going to win this one!" << endl;
  }

  virtual ~Player() = default;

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
  Cheater(GenericEventSourcePtr<LotteryEvent> lottery, string name)
    : Player(lottery, name)
  {
    cout << name_ << " : Lets make sure I wind this one!" << endl;
  }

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
  DisinterestedPlayer(GenericEventSourcePtr<LotteryEvent> lottery, string name)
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
  Animal(GenericEventSourcePtr<LotteryEvent> lottery, string name)
    : Player(lottery, name) {}

  void handleEvent(shared_ptr<LotteryEvent> event) override final {
    if (event->getEventType() != LotteryEventType::DISQUALIFIED) {
      if (event->getName() == name_) {
        throw runtime_error("Wait, animals can enter and win lotteries?");
      }
    }
  }
};

int main() {
  { // scoped setup to showcase memory cleanup from smart ptrs
    auto start = chrono::high_resolution_clock::now();

    auto eurojackpot = make_shared<Lottery>();
    auto source =
      make_shared<GenericEventSource<LotteryEvent,Lottery::DetachHandle>>(
        eurojackpot);
    auto tod = make_shared<DisinterestedPlayer>(source, "Tod");
    auto calus = make_shared<DisinterestedPlayer>(source, "Calus");
    { // scoped registration to showcase listener detachment
      auto mortarius = new DisinterestedPlayer(source, "Mortarius");
      // scope stops access to mortarius after it is deleted
      delete mortarius;
    }
    auto darius = make_shared<Player>(source, "Darius");
    auto rob = make_shared<Cheater>(source, "Rob");
    auto steal = make_shared<Cheater>(source, "Steal");
    auto bob = make_shared<Player>(source, "Bob");

    eurojackpot->disqualify("Rob");
    eurojackpot->disqualify("Calus");
    eurojackpot->disqualify("Darius");
    eurojackpot->setWinner("Tod");

    eurojackpot.reset(); // reseting the last shared_ptr calls it's destructor

    auto end = chrono::high_resolution_clock::now();
    cout << " Eurojackpot lottery took: "
         << chrono::duration_cast<chrono::milliseconds>(end - start).count()
         << " milliseconds to finish!" << endl;
  }

  auto nonsense_lottery = make_shared<Lottery>();
  auto nonsensource =
      make_shared<GenericEventSource<LotteryEvent,Lottery::DetachHandle>>(
        nonsense_lottery);
  auto dovydas = make_shared<DisinterestedPlayer>(nonsensource, "Dovydas");
  auto cheetah = make_shared<Animal>(nonsensource, "Cheetah");

  nonsense_lottery->setWinner("Cheetah");
  nonsense_lottery.reset(); // handle thrown exception

  return EXIT_SUCCESS;
}