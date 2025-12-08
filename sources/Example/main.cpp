#include "ListenerFactory.hpp"
#include "Source.hpp"

#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
#include "ThreadPool.hpp"
#endif

#include <functional>
#include <iostream>
#include <mutex>
#include <vector>

using namespace std;
using namespace Event_Model;

enum class LotteryEventType : uint8_t { WON, DISQUALIFIED };
mutex printer_mutex;

void print(const string& msg) {
  auto lock = scoped_lock(printer_mutex);
  cout << msg << endl;
}

void handleException(const exception_ptr& ex) {
  try {
    if (ex) {
      rethrow_exception(ex);
    }
  } catch (const exception& e) {
    auto lock = scoped_lock(printer_mutex);
    cerr << "Exception: " << e.what() << endl;
  }
}

struct LotteryEvent {
  LotteryEvent(string person_name, LotteryEventType event_type)
      : name_(move(person_name)), event_(event_type) {}

  string getName() const { return name_; }

  LotteryEventType getEventType() const { return event_; }

  string toString() const {
    return name_ + " " +
        (event_ == LotteryEventType::WON ? "Won" : "Disqualified");
  }

private:
  string name_;
  LotteryEventType event_;
};

struct Lottery : public Source<LotteryEvent> {
  Lottery(const Event_Model::FirstConnection& first_connection_cb = nullptr,
      const Event_Model::LastDisconnection& last_disconnection_cb = nullptr)
      : Source<LotteryEvent>(first_connection_cb, last_disconnection_cb) {
    print("~~~~~~~~~~~~ A New Lottery Has Started! ~~~~~~~~~~~~");
  }

  ~Lottery() override {
    print("~~~~~~~~~~~~ The Lottery Has Ended! ~~~~~~~~~~~~");
    try {
      announceWinner();
    } catch (...) {
      // Make sure to handle exceptions in dtor
      handleException(current_exception());
    }
  }

  void setWinner(string name) { winner_ = move(name); }

  void disqualify(const string& name) {
    auto event =
        make_shared<LotteryEvent>(name, LotteryEventType::DISQUALIFIED);
    notify(event);
    print(event->getName() + " has been disqualified for cheating.");
  }

  void announceWinner() {
    try {
      if (!winner_.empty()) {
        auto event = make_shared<LotteryEvent>(winner_, LotteryEventType::WON);
        notify(event);
        print(event->getName() + " won the lottery!");
      } else {
        print("No one has won this Lottery. The Prize is still unclaimed for "
              "the next Lottery!");
      }
      print("All participants have been notified!");
    } catch (const exception& ex) {
      print("An exception occurred during winner announcement. Exception: " +
          string(ex.what()));
    }
  }

private:
  string winner_;
};

struct Player {
  using EventPtr = Listener<LotteryEvent>::EventPtr;

  Player(shared_ptr<Lottery> lottery, const string& name, const string& msg)
      : name_(name) {
    listener_ = makeListener<LotteryEvent>(
        [this](const EventPtr& event) { this->handleEvent(event); },
        &handleException, // you can also use direct function pointers
        move(lottery));
    react(msg);
  }

  Player(shared_ptr<Lottery> lottery, const string& name)
      : Player(move(lottery), name, "I hope I win this one!") {}

  virtual ~Player() = default;

  virtual void handleEvent(const EventPtr& event) {
    if (event->getName() == name_) {
      if (event->getEventType() == LotteryEventType::DISQUALIFIED) {
        react("Why was I disqualified? The Lottery is fixed!");
      } else {
        react("I WON! I CAN'T BELIEVE IT. I WON!");
      }
    } else if (event->getEventType() == LotteryEventType::DISQUALIFIED) {
      react("How is it even possible to cheat, " + event->getName() + "?");
    } else {
      react("Congratulations, " + event->getName() + "!");
    }
  }

protected:
  void react(const string& msg) const { print(name_ + ": " + msg); }

  string name_;
  ListenerPtr<LotteryEvent> listener_;
};

struct Cheater : public Player {
  Cheater(const shared_ptr<Lottery>& lottery, const string& name)
      : Player(lottery, name, "Lets make sure I win this one!") {}

  void handleEvent(const EventPtr& event) final {
    if (event->getName() == name_) {
      if (event->getEventType() == LotteryEventType::DISQUALIFIED) {
        react("Dammit, I was caught...");
      } else {
        react("Mwahahahahahaha");
      }
    } else if (event->getEventType() == LotteryEventType::DISQUALIFIED) {
      react("You suck, " + event->getName() + "!");
    } else {
      react(event->getName() + " surely cheated. What a cheater!");
    }
  }
};

struct DisinterestedPlayer : public Player {
  DisinterestedPlayer(const shared_ptr<Lottery>& lottery, const string& name)
      : Player(lottery, name, "zZz") {}

  void handleEvent(const EventPtr& event) final {
    if (event->getName() == name_) {
      if (event->getEventType() == LotteryEventType::DISQUALIFIED) {
        react("Disqualified from what?");
      } else {
        react("I won something?");
      }
    }
  }
};

struct Animal : public Player {
  Animal(const shared_ptr<Lottery>& lottery, const string& name)
      : Player(lottery, name, "Rawwwwr!") {}

  void handleEvent(const EventPtr& event) final {
    if (event->getName() == name_ &&
        event->getEventType() != LotteryEventType::DISQUALIFIED) {
      throw runtime_error("Wait, animals can enter and win lotteries?");
    }
  }
};

int main() {
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  Simple_Thread_Pool::Manager::initialise();
#endif
  auto status = EXIT_FAILURE;
  try {
    { // scoped setup to showcase memory cleanup from smart ptrs
      vector<shared_ptr<Player>> players;
      auto eurojackpot = make_shared<Lottery>();

      players.emplace_back(
          make_shared<DisinterestedPlayer>(eurojackpot, "Tod"));
      players.emplace_back(
          make_shared<DisinterestedPlayer>(eurojackpot, "Calus"));
      { // scoped registration to showcase listener detachment
        auto* mortarius = new DisinterestedPlayer(eurojackpot, "Mortarius");
        // scope stops access to mortarius after it is deleted
        delete mortarius;
      }

      players.emplace_back(make_shared<Player>(eurojackpot, "Darius"));
      players.emplace_back(make_shared<Cheater>(eurojackpot, "Cheat"));
      players.emplace_back(make_shared<Cheater>(eurojackpot, "Steal"));
      players.emplace_back(make_shared<Player>(eurojackpot, "Bob"));
      print("~~~~~~~~~~~~ Player Registration Has Ended! ~~~~~~~~~~~~");

      eurojackpot->disqualify("Cheat");
      eurojackpot->disqualify("Calus");
      eurojackpot->disqualify("Darius");
      eurojackpot->setWinner("Tod");

      eurojackpot.reset(); // reseting the last shared_ptr calls it's destructor
      players.clear(); // clearing player vector calls Listener destructors,
                       // thus waiting until all events were processed
    }

    // Create an event source that uses FirstConnection and LastDisconnection
    // callbacks
    auto nonsense_lottery = make_shared<Lottery>(
        []() { print("First player registered for the Nonsense Lottery"); },
        []() {
          print("Oh no, this should never happen, since players outlive the "
                "lottery!");
        });
    auto dovydas = make_shared<Player>(nonsense_lottery, "Dovydas");
    auto cheetah = make_shared<Animal>(nonsense_lottery, "Cheetah");

    nonsense_lottery->setWinner("Cheetah");
    nonsense_lottery->announceWinner(); // handle thrown exception
    nonsense_lottery->disqualify("Cheetah");
    cheetah.reset();
    nonsense_lottery->setWinner("Dovydas");
    nonsense_lottery.reset(); // announce new winner via destruction

    dovydas.reset(); // wait until last listener processed all events

    cout << "End of examples!" << endl;

    status = EXIT_SUCCESS;
  } catch (const exception& ex) {
    cerr << "An unhandled exception was caught: " << ex.what() << endl;
  }
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  Simple_Thread_Pool::Manager::terminate();
#endif
  return status;
}
