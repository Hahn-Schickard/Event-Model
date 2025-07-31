#ifndef __EVENT_MODEL_SOURCE_HPP
#define __EVENT_MODEL_SOURCE_HPP

#include "SourceInterface.hpp"

#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
#include <mutex>
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4

namespace Event_Model {

/**
 * @brief Internal implementation details of Event_Model library
 * Used to separate templated code from the publicly accessible symbols
 *
 * Symbols, defined in this namespace SHOULD NOT be used outside the library
 * implementation
 *
 */
namespace details {

/**
 * @brief PImpl interface for internal Event_Model::Source::subscribe() and
 * Event_Model::Source::notify() method implementation
 *
 */
struct DecoupledSource {
  virtual ~DecoupledSource() = default;

  virtual ConnectionPtr subscribe(TypeErasedCallbackPtr&&) = 0;

  virtual void notify() = 0;
};

using DecoupledSourcePtr = std::unique_ptr<DecoupledSource>;

/**
 * @brief Helper method to obtain the concrete
 * Event_Model::details::DecoupledSource implementation
 *
 * @return DecoupledSourcePtr
 */
DecoupledSourcePtr makeDecoupledSource();

/**
 * @brief Type Erased Wrapper for the event handler callback with the ability to
 * set Event Value notifications
 *
 * @tparam Event - dispatched notification data type, same as
 * Event_Model::SourceInterface<Event>
 */
template <typename Event> struct SourceCallback : public TypeErasedCallback {
  using EventPtr = typename SourceInterface<Event>::EventPtr;
  using Callback = typename SourceInterface<Event>::Callback;

  explicit SourceCallback(Callback&& callback)
      : callback_(std::move(callback)) {}

  void call() const override {
    if (value_) {
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
      // ensure that no new new event value can set while listeners are being
      // notified
      std::unique_lock guard(mx_);
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
      callback_(value_);
    }
  }

  /**
   * @brief Static setter method to set the latest event value, that will be
   * used to notify all registered Listeners
   *
   * All registered listeners, SHOULD get the same event value, hence this is
   * static
   *
   * @param value - dispatched event notification
   */
  static void value(const EventPtr& value) {
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
    // ensure that no listeners can can be notified while a new event value
    // is being set
    std::unique_lock guard(mx_);
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
    value_ = value;
  }

private:
  Callback callback_;
  inline static EventPtr value_ = {};
#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
  // using mutex may be overkill, but better safe than sorry
  inline static std::mutex mx_ = {};
#endif //__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
};
} // namespace details

/**
 * @brief Indicates that a given Event Handler callback was not instantiated
 *
 */
struct EmptyCallback : std::invalid_argument {
  EmptyCallback() : invalid_argument("Event Handler can not be empty") {}
};

/**
 * @brief Indicates that a given Event Value was not instantiated
 *
 */
struct EmptyEventValue : std::invalid_argument {
  EmptyEventValue() : invalid_argument("Event Value can not be empty") {}
};

/**
 * @brief Concrete implementation of Event_Model::SourceInterface class
 *
 * @tparam Event - dispatched notification data type, same as the
 * Event_Model::SourceInterface<Event>
 */
template <typename Event> struct Source : public SourceInterface<Event> {
  using EventPtr = typename SourceInterface<Event>::EventPtr;
  using Callback = typename SourceInterface<Event>::Callback;

  ~Source() override = default;

  ConnectionPtr subscribe(Callback&& handler) override {
    if (handler) {
      auto tes =
          std::make_unique<details::SourceCallback<Event>>(std::move(handler));
      return source_->subscribe(std::move(tes));
    } else {
      throw EmptyCallback();
    }
  }

  void notify(const EventPtr& event) override {
    if (event) {
      details::SourceCallback<Event>::value(event);
      source_->notify();
    } else {
      throw EmptyEventValue();
    }
  }

private:
  details::DecoupledSourcePtr source_ = details::makeDecoupledSource();
};

template <typename Event> using SourcePtr = std::shared_ptr<Source<Event>>;
} // namespace Event_Model

#endif //__EVENT_MODEL_SOURCE_HPP
