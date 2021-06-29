#ifndef __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP
#define __EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP

#include <functional>
#include <memory>

namespace Event_Model {

template <typename EventType>
using HandleEventCallback = std::function<void(std::shared_ptr<EventType>)>;
template <typename EventType> using EventPtr = std::shared_ptr<EventType>;

template <typename EventType, typename DetachHandle_>
struct EventSourceInterface {

  using DetachHandle = DetachHandle_;

  virtual DetachHandle attach(
    HandleEventCallback<EventType> &&listener_callback) = 0;

  virtual void detach(DetachHandle && callback_id) = 0;

protected:
  virtual void notify(EventPtr<EventType> /*event*/) = 0;
};

template <typename EventType, typename DetachHandle>
using EventSourceInterfacePtr
  = std::weak_ptr<EventSourceInterface<EventType,DetachHandle>>;


template <typename EventType>
struct GenericEventSourceInterface {
  // hides the DetachHandle type in a lambda

  using detacher = std::function<void()>;

  virtual detacher attach(
    HandleEventCallback<EventType> &&listener_callback) = 0;
};

template <typename EventType>
using GenericEventSourcePtr =
  std::weak_ptr<GenericEventSourceInterface<EventType>>;

template <typename EventType, typename DetachHandle>
struct GenericEventSource : public GenericEventSourceInterface<EventType> {

  using Interface = GenericEventSourceInterface<EventType>;

  GenericEventSource(EventSourceInterfacePtr<EventType,DetachHandle> base)
    : weak_base(base) {}

  virtual typename Interface::detacher attach(
    HandleEventCallback<EventType> &&listener_callback)
  {
    if (auto base = weak_base.lock()) {
      auto handle = base->attach(std::move(listener_callback));
      auto wb = weak_base;
      return [handle,wb]() {
        if (auto base = wb.lock())
          base->detach(DetachHandle(handle));
      };
    } else
      // the base source is dead; we can silently enter NOOP mode
      return [](){};
  }

private:
  EventSourceInterfacePtr<EventType,DetachHandle> weak_base;
};


} // namespace Event_Model

#endif //__EVENT_MODEL_EVENT_SOURCE_INTERFACE_HPP