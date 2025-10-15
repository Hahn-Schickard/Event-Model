#ifndef __EVENT_MODEL_LISTENER_HPP
#define __EVENT_MODEL_LISTENER_HPP

#include "Connection.hpp"

#include <functional>
#include <memory>
#include <stdexcept>

namespace Event_Model {

/**
 * @brief Indicates that a given Event_Model::Source is not set
 *
 */
struct SourceNotInstantiated : std::invalid_argument {
  SourceNotInstantiated()
      : invalid_argument("Event source is not instantiated") {}
};

/**
 * @brief Indicates that a given Event Handler callback no longer exists
 *
 * This can happen if the given callback was destroyed or otherwise deallocated
 * before the Event_Model::Listener was destroyed
 */
struct CallbackNotAvailable : std::runtime_error {
  CallbackNotAvailable() : runtime_error("Event handler callback is not set") {}
};

using ExceptionHandler = std::function<void(const std::exception_ptr&)>;

/**
 * @brief Base listener implementation that handles event notifications and any
 * exceptions thrown from said event notifications
 *
 * @note Full implementation details are hidden, this class functions as a
 * standard interface
 *
 * @tparam Event - dispatched notification data type, same as the Source
 */
template <typename Event> struct Listener {
  using EventPtr = std::shared_ptr<Event>;
  using Callback = std::function<void(const EventPtr&)>;
  using Connector = std::function<ConnectionPtr(Callback&&)>;

protected:
  /**
   * @brief Create the base listener implementation
   *
   * @attention DO NOT create listener instances on your own. Use
   * makeListener() builder function from the ListenerFactory.hpp header
   *
   * @param callback - a callable object that is used to process the event
   * notification. Preferably, lambdas or std::function instances
   * @param handler - a callable object that is used to handle any
   * thrown exceptions
   */
  Listener(Callback&& callback, const ExceptionHandler& handler)
      : callback_(std::move(callback)), error_(handler) {}

  virtual ~Listener() = default;

  /**
   * @brief Default event handler implementation, used by concrete listener
   * implementations
   *
   * @param event - dispatched event notification
   */
  void handle(const EventPtr& event) {
    try {
      if (callback_) {
        callback_(event);
      } else {
        throw CallbackNotAvailable();
      }
    } catch (...) {
      error_(std::current_exception());
    }
  }

  Callback callback_;
  ExceptionHandler error_;
  ConnectionPtr connection_ = {};
};

template <typename Event> using ListenerPtr = std::shared_ptr<Listener<Event>>;
} // namespace Event_Model

#endif //__EVENT_MODEL_LISTENER_HPP
