#ifndef __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP
#define __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP

#include <functional>
#include <memory>

namespace Event_Model {

template <typename EventType>
using HandleEventCallback = std::function<void(std::shared_ptr<EventType>)>;
template <typename EventType> using EventPtr = std::shared_ptr<EventType>;

// Forward declare EventListenerInterface so we can befriend it
template <typename EventType> class EventListenerInterface;

template <typename EventType> struct EventSourceInterface {
  virtual bool hasListeners() = 0;

  virtual size_t currentListenerCount() = 0;

protected:
  virtual size_t attach(HandleEventCallback<EventType>&& listener_callback) = 0;

  virtual void detach(size_t callback_id) = 0;

  using ExceptionHandler = std::function<void(const std::exception_ptr&)>;

  EventSourceInterface(ExceptionHandler handler) : handler_(handler) {}

  virtual ~EventSourceInterface() = default;

  virtual void notify(EventPtr<EventType> /*event*/) = 0;

  friend class EventListenerInterface<EventType>;

  ExceptionHandler handler_;
};

template <typename EventType>
using EventSourceInterfacePtr = std::weak_ptr<EventSourceInterface<EventType>>;

} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP