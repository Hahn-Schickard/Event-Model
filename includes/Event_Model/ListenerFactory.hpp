#ifndef __EVENT_MODEL_BUILDER_HPP
#define __EVENT_MODEL_BUILDER_HPP

#include "SourceInterface.hpp"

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
 * @brief Used to create the correct listener instance to any source-like
 * object/function, based on the operation mode.
 *
 * If library is configured to work in multithreaded operation mode, uses
 * Event_Model::details::AsyncListener as the concrete Listener implementation,
 * otherwise Event_Model::details::SimpleListener implementation is used
 *
 * @attention No safety guarantees apply for the event handling mechanism if a
 * given connector callable object does not call the
 * SourceInterfacePtr<Event>::subscribe() method
 *
 * @tparam Event - notification event type
 * @param callback - a callable object that is used to process the event
 * notification. Preferably, lambdas or std::function instances
 * @param exception_handler - a callable object that is used to handle any
 * thrown exceptions when event notifications are being processed
 * @param connector - a callable object that hides the
 * SourceInterfacePtr::subscribe() method
 * @param priority- event processing priority, only used in
 * multi-threaded mode, higher value means higher priority, 0
 * represents normal priority
 * @return Event_Model::ListenerPtr<Event> - correct listener implementation
 */
template <typename Event>
ListenerPtr<Event> makeListener(
    const typename Listener<Event>::Callback& callback,
    const ExceptionHandler& exception_handler,
    typename Listener<Event>::Connector&& connector,
    [[maybe_unused]] int8_t priority = 0) {
  auto listener = std::make_shared<ListenerType<Event>>(
      std::move(callback), exception_handler, std::move(connector));
#ifdef __EVENT_MODEL_PRIORITY_QUEUE_CXX_17_7ADD
  listener->priority(priority);
#endif
  return listener;
}

/**
 * @brief Used to create the correct listener instance, based on the operation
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
 * multi-threaded mode, higher value means higher priority, 0
 * represents normal priority
 * @return Event_Model::ListenerPtr<Event> - correct listener implementation
 */
template <typename Event>
ListenerPtr<Event> makeListener(
    const typename Listener<Event>::Callback& callback,
    const ExceptionHandler& exception_handler, SourceInterfacePtr<Event> source,
    int8_t priority = 0) {
  if (!source) {
    throw SourceNotInstantiated();
  }

  return makeListener<Event>(std::move(callback), exception_handler,
      std::bind(
          &SourceInterface<Event>::subscribe, source, std::placeholders::_1),
      priority);
}
} // namespace Event_Model

#endif //__EVENT_MODEL_BUILDER_HPP