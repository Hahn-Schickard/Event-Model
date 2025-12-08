#ifndef __EVENT_MODEL_SOURCE_INTERFACE_HPP
#define __EVENT_MODEL_SOURCE_INTERFACE_HPP

#include "Connection.hpp"

#include <functional>
#include <memory>
#include <stdexcept>

/**
 * @brief Publicly accessible symbols of Event_Model library
 *
 */
namespace Event_Model {

/**
 * @brief Generic Event Source interface
 *
 * This class is used by the listeners to automatically call the concrete
 * Event_Model::SourceInterface::subscribe() implementation during listener
 * creation
 *
 * @attention DO NOT create SourceInterface instances without a concrete
 * implementation. Use Source class for default implementation, or provide your
 * own specialization of this class
 *
 * @tparam Event - dispatched notification data type
 */
template <typename Event> struct SourceInterface {
  using EventPtr = std::shared_ptr<Event>;
  using Callback = std::function<void(const EventPtr&)>;

  virtual ~SourceInterface() = default;

  /**
   * @brief Subscribe to event notifications
   *
   * Used by the Listener class to automatically subscribe to this instance
   *
   * @attention The resulting Event_Model::ConnectionPtr instance must be kept
   * alive for the entire lifetime of Callback
   *
   * @param handler - listener's event handler callback
   * @return Event_Model::ConnectionPtr - used to manage the connection between
   * the Listener and the Source
   */
  [[nodiscard]] virtual ConnectionPtr subscribe(Callback&&) = 0;

  /**
   * @brief Used to dispatch events to all Source listeners
   *
   * @param event - notification event value
   */
  virtual void notify(const EventPtr&) = 0;

  /**
   * @brief Get the number of current open connections
   *
   * @return size_t
   */
  virtual size_t connectionCount() = 0;

  /**
   * @brief A helper method that tries to creates a valid Event Value and notify
   * the listeners with it
   *
   * @tparam Arg - Argument pack for event value construction
   * @param args - event value constructor arguments
   */
  template <typename... Arg> void make_notify(Arg&&... args) {
    notify(std::make_shared<Event>(std::forward<Arg>(args)...));
  }
};

template <typename Event>
using SourceInterfacePtr = std::shared_ptr<SourceInterface<Event>>;
} // namespace Event_Model

#endif //__EVENT_MODEL_SOURCE_INTERFACE_HPP