#ifndef __EVENT_MODEL_BUILDER_HPP
#define __EVENT_MODEL_BUILDER_HPP

#include <cstdint>

#ifdef __EVENT_MODEL_MULTITHREADED_CXX_17_6DF4
#include "details/AsyncListener.hpp"

template <typename Event>
using ListenerType = Event_Model::details::AsyncListener<Event>;
#else
#include "details/SimpleListener.hpp"

template <typename Event>
using ListenerType = Event_Model::details::SimpleListener<Event>;
#endif

namespace Event_Model {
/**
 * @brief Used to create the correct listener instance, based the operation
 * mode.
 *
 * If library is configured to work in multithreaded operation mode, uses
 * Event_Model::details::AsyncListener as the concrete Listener implementation,
 * otherwise Event_Model::details::SimpleListener implementation is used
 *
 * @tparam Event - notification event type
 * @param callback - a callable object that is used to process the event
 * notification. Preferably, lambdas or std::function instances
 * @param exception_handler - a callable object that is used to handle any
 * thrown exceptions when event notifications are being processed
 * @param source - event source that will be listened to
 * @param priority - event processing priority, only used in
 * multi-threaded mode
 * @return Event_Model::ListenerPtr<Event> - correct listener implementation
 */
template <typename Event>
ListenerPtr<Event> makeListener(typename Listener<Event>::Callback&& callback,
    const ExceptionHandler& exception_handler, SourceInterfacePtr<Event> source,
    [[maybe_unused]] int8_t priority = 0) {
  auto listener = std::make_shared<ListenerType<Event>>(
      std::move(callback), exception_handler, source);
#ifdef __EVENT_MODEL_PRIORITY_QUEUE_CXX_17_7ADD
  listener->priority(priority);
#endif
  return listener;
}
} // namespace Event_Model

#endif //__EVENT_MODEL_BUILDER_HPP