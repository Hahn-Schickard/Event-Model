#include "AsyncEventSource.hpp"
#include "EventListenerInterface.hpp"

#include <chrono>
#include <functional>
#include <iostream>
#include <thread>

using namespace std;
using namespace Event_Model;

enum class LotteryEventType { WON, DISQUALIFIED };

class LotteryEvent {
  string name_;
  LotteryEventType event_;

public:
  LotteryEvent(string person_name, LotteryEventType event_type)
      : name_(move(person_name)), event_(event_type) {}

  const string& getName() const { return name_; }
  LotteryEventType getEventType() const { return event_; }

  string toString() const {
    return name_ + " " +
        (event_ == LotteryEventType::WON ? "Won" : "Disqualified");
  }
};

void handleException(const exception_ptr& ex) {
  try {
    if (ex) {
      rethrow_exception(ex);
    }
  } catch (const exception& e) {
    cout << e.what() << endl;
  }
}

struct Lottery : public AsyncEventSource<LotteryEvent> {
  Lottery() : AsyncEventSource(bind(&handleException, placeholders::_1)) {
    cout << "~~~~~~~~~~~~ A New Lottery Has Started! ~~~~~~~~~~~~" << endl;
  }

  // NOLINTNEXTLINE
  ~Lottery() {
    cout << "~~~~~~~~~~~~ The Lottery Has Ended! ~~~~~~~~~~~~" << endl;
    announceWinner();
  }

  void setWinner(string name) { winner_ = move(name); }

  void disqualify(const string& name) {
    cout << name << " has been disqualified for cheating." << endl;
    notify(make_shared<LotteryEvent>(name, LotteryEventType::DISQUALIFIED));
  }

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

private:
  string winner_ = string();
};

class Player : public EventListenerInterface<LotteryEvent> {
protected:
  string name_;

public:
  Player(const shared_ptr<Lottery>& lottery, string name)
      : EventListenerInterface(lottery), name_(move(name)) {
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
  Cheater(const shared_ptr<Lottery>& lottery, string name)
      : Player(lottery, move(name)) {
    cout << name_ << " : Lets make sure I wind this one!" << endl;
  }

  void handleEvent(shared_ptr<LotteryEvent> event) final {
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
  DisinterestedPlayer(const shared_ptr<Lottery>& lottery, string name)
      : Player(lottery, move(name)) {}

  void handleEvent(shared_ptr<LotteryEvent> event) final {
    this_thread::sleep_for(100ms);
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
  Animal(const shared_ptr<Lottery>& lottery, string name)
      : Player(lottery, move(name)) {}

  void handleEvent(shared_ptr<LotteryEvent> event) final {
    if (event->getEventType() != LotteryEventType::DISQUALIFIED) {
      if (event->getName() == name_) {
        throw runtime_error("Wait, animals can enter and win lotteries?");
      }
    }
  }
};

int main() {
  try {
    { // scoped setup to showcase memory cleanup from smart ptrs
      auto start = chrono::high_resolution_clock::now();

      auto eurojackpot = make_shared<Lottery>();
      auto tod = make_shared<DisinterestedPlayer>(eurojackpot, "Tod");
      auto calus = make_shared<DisinterestedPlayer>(eurojackpot, "Calus");
      { // scoped registration to showcase listener detachment
        auto* mortarius = new DisinterestedPlayer(eurojackpot, "Mortarius");
        // scope stops access to mortarius after it is deleted
        delete mortarius;
      }
      auto darius = make_shared<Player>(eurojackpot, "Darius");
      auto rob = make_shared<Cheater>(eurojackpot, "Rob");
      auto steal = make_shared<Cheater>(eurojackpot, "Steal");
      auto bob = make_shared<Player>(eurojackpot, "Bob");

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
    auto dovydas =
        make_shared<DisinterestedPlayer>(nonsense_lottery, "Dovydas");
    auto cheetah = make_shared<Animal>(nonsense_lottery, "Cheetah");

    nonsense_lottery->setWinner("Cheetah");
    nonsense_lottery->announceWinner(); // handle thrown exception
    this_thread::sleep_for(2s);
    nonsense_lottery->disqualify("Cheetah");
    nonsense_lottery->setWinner("Dovydas");
    nonsense_lottery.reset(); // announce new winner

    cout << "End of examples!" << endl;

    return EXIT_SUCCESS;
  } catch (const exception& ex) {
    cerr << "An unhandeled exception was caught: " << ex.what() << endl;
    return EXIT_FAILURE;
  }
}