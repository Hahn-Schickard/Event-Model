#ifndef __EVENT_MODEL_ASYNC_LISTENER_HPP
#define __EVENT_MODEL_ASYNC_LISTENER_HPP

#include "../Listener.hpp"

#include <cstdint>

namespace Event_Model::details {

/**
 * @brief PImpl interface for internal listener event processing mechanism
 *
 */
struct EventProcessor {
  /**
   * @brief Calling the destructor causes the event processor to wait until all
   * submitted tasks were processed
   *
   * @attention This MAY be infinitely blocking, if one of the submitted
   * Event_Model::details::TypeErasedCallback::call() executions is infinitely
   * blocking
   *
   */
  virtual ~EventProcessor() = default;

  /**
   * @brief Set the event processing priority for the thread pool tasks
   *
   * @attention Priority value is ignored if CMake option PRIORITY_LISTENERS is
   * set to OFF
   *
   * @param priority - 0 is normal priority, 127 is highest and -127 is lowest
   * priority
   */
  virtual void priority(int8_t) = 0;

  /**
   * @brief Add a new processing task to the internal thread pool
   *
   * @param event - notification event value
   */
  virtual void process(TypeErasedCallbackPtr&&) = 0;
};

using EventProcessorPtr = std::unique_ptr<EventProcessor>;

/**
 * @brief Helper method to obtain the concrete
 * Event_Model::details::EventProcessor implementation
 *
 * @param exception_handler - a callable object that is used to handle any
 * thrown exceptions when event notifications are being processed
 * @return EventProcessorPtr - concrete Event_Model::details::EventProcessor
 * interface implementation
 */
EventProcessorPtr makeEventProcessor(const ExceptionHandler& exception_handler);

/**
 * @brief Type Erased Wrapper for the event handler callback, used by the
 * Event_Model::details::EventProcessor
 *
 * @tparam Event - notification event data type, same as the
 * Event_Model::SourceInterface<Event>
 */
template <typename Event>
struct AsyncListenerCallback final : public TypeErasedCallback {
  using EventPtr = typename Listener<Event>::EventPtr;
  using Callback = typename Listener<Event>::Callback;

  /**
   * @brief Create a type erased wrapper instance for the event handler
   * callback
   *
   * @param argument - dispatched event value
   * @param callback - event handler callback
   */
  AsyncListenerCallback(const EventPtr& argument, const Callback& callback)
      : argument_(argument), callback_(callback) {}

  void call() const override { callback_(argument_); }

private:
  EventPtr argument_;
  Callback callback_;
};

/**
 * @brief Multi-threaded Event_Model::Listener implementation
 *
 * @tparam Event - dispatched notification data type, same as the
 * Event_Model::SourceInterface<Event>
 */
template <typename Event> struct AsyncListener final : public Listener<Event> {
  using EventPtr = typename Listener<Event>::EventPtr;
  using Callback = typename Listener<Event>::Callback;
  using Connector = typename Listener<Event>::Connector;

  AsyncListener(Callback&& callback, const ExceptionHandler& handler,
      Connector&& connector)
      : Listener<Event>(std::move(callback), handler),
        processor_(makeEventProcessor(handler)) {
    if (connector) {
      this->connection_ =
          connector([this](const EventPtr& event) { this->add(event); });
    } else {
      throw SourceNotInstantiated();
    }
  }

  /**
   * @brief Disconnect from the Event_Model::SourceInterface and wait until all
   * of the dispatched event processing completion tokens were cleared
   *
   * @attention May block infdefinetfly if given callback can infinitely block
   *
   */
  ~AsyncListener() override {
    if (this->connection_) {
      this->connection_.reset();
    }
    processor_.reset();
  }

  /**
   * @brief Set the event processing priority for the thread-pool tasks
   *
   * @attention Priority value is ignored if CMake option PRIORITY_LISTENERS is
   * set to OFF
   *
   * @param priority - 0 is normal priority, 127 is highest and -127 is lowest
   * priority
   */
  void priority(int8_t priority) { processor_->priority(priority); }

private:
  /**
   * @brief Add a new event processing task to the thread pool and try to clear
   * completion tokens
   *
   * @param event - notification event value
   */
  void add(const EventPtr& event) {
    auto callback = std::make_unique<AsyncListenerCallback<Event>>(
        event, std::bind(&AsyncListener::handle, this, std::placeholders::_1));
    processor_->process(std::move(callback));
  }

  EventProcessorPtr processor_;
};

} // namespace Event_Model::details

#endif //__EVENT_MODEL_ASYNC_LISTENER_HPP
