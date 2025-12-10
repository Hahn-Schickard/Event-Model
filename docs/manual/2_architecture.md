# Architecture

As stated in the beginning, the main goal of this project is to implement the [*Observer*](https://archive.org/details/designpatternsel00gamm/page/292/mode/2up) pattern as a C++17 library. A simplified UML class diagram can be seen bellow.

### Simplified Class Diagram

@image html images/Simplified_Event_Model.png width=800px

The shown class diagram differs a bit from the original [*Observer*](https://archive.org/details/designpatternsel00gamm/page/292/mode/2up) pattern, since it introduces the `Connection` class, which is inspired by Boost.Signals2 and [Pierre-Antoine Lacaze's Sigslot](https://github.com/palacaze/sigslot) libraries. This class removes the **Listener** lifetime management responsibility from the **Source** and moves it instead to the **Listener**. As long as the `Connection` class lives, **Event** notifications are sent from the **Source** to the **Listener**. Since the **Listener** exclusively owns the `Connection` class, **Event** notifications are sent to the **Listener** as long as it is alive.

However, since one of the design goals of this project is to have full decoupling from the implementation details, the reality of this design is much closer, though not exact, to the one shown bellow.

### Implementation Class Diagram

@image html images/Event_Model.png width=1400px

Due to the [PImpl](https://en.cppreference.com/w/cpp/language/pimpl.html) and [Type Erasure](https://www.modernescpp.com/index.php/type-erasure/) techniques, the implementation of the [*Observer*](https://archive.org/details/designpatternsel00gamm/page/292/mode/2up) pattern is much more complicated, than the original idea. This complexity is necessary to move the templated C++ code into source compilation, without having to resort to forward declaring the templated **Event** parameter for all possible **Source** and **Listener** instances (which on it's own is an impossibility), or leaving entire templated code in the header files (which would break one of the design goals).