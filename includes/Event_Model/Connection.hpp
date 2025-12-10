#ifndef __EVENT_MODEL_CONNECTION_INTERFACE_HPP
#define __EVENT_MODEL_CONNECTION_INTERFACE_HPP

#include <memory>

namespace Event_Model {
/**
 * @brief A Wrapper interface for Source-Listener connection lifetime management
 *
 * Destroying the object of this class, disconnects the listener from it's
 * source, so no new events can be dispatched to the Listener that is being
 * managed by the specific instance
 */
struct Connection {
  virtual ~Connection() = default;
};

using ConnectionPtr = std::shared_ptr<Connection>;

namespace details {

/**
 * @brief Wrapper interface that is used to erase templated Callback callable
 *
 */
struct TypeErasedCallback {
  virtual ~TypeErasedCallback() = default;

  virtual void call() const = 0;
};

using TypeErasedCallbackPtr = std::unique_ptr<TypeErasedCallback>;
} // namespace details
} // namespace Event_Model
#endif //__EVENT_MODEL_CONNECTION_INTERFACE_HPP