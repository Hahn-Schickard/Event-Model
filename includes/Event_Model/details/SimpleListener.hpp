#ifndef __EVENT_MODEL_SIMPLE_LISTENER_HPP
#define __EVENT_MODEL_SIMPLE_LISTENER_HPP

#include "../Listener.hpp"

namespace Event_Model::details {
/**
 * @brief Single-threaded Event_Model::Listener implementation
 *
 * @tparam Event - dispatched notification data type, same as the
 * Event_Model::SourceInterface<Event>
 */
template <typename Event> struct SimpleListener final : public Listener<Event> {
  using EventPtr = typename Listener<Event>::EventPtr;
  using Callback = typename Listener<Event>::Callback;

  SimpleListener(Callback&& callback, const ExceptionHandler& handler,
      SourceInterfacePtr<Event> source)
      : Listener<Event>(std::move(callback), handler) {
    if (source) {
      this->connection_ = source->subscribe(
          [this](const EventPtr& event) { this->handle(event); });
    } else {
      throw SourceNotInstantiated();
    }
  }

  /**
   * @brief Automatically disconnects from Event_Model::SourceInterface after
   * the last dispatched event was processed
   *
   */
  ~SimpleListener() override = default;
};
} // namespace Event_Model::details

#endif //__EVENT_MODEL_SIMPLE_LISTENER_HPP
