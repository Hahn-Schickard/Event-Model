# Introduction
## Description

This library provides a generic [*Observer*](https://archive.org/details/designpatternsel00gamm/page/292/mode/2up) pattern implementation with value push mechanism for C++17. 

In this library, the subject (the class that dispatches the value changes) is called the **Source**, the observer (the class that receives said value changes from the subject) is called the **Listener** and the value changes dispatched from the subject to all of it's observers are called **Events**. 

## Why use this library

This library provides various thread-safety features for the *Observer* pattern. For example, automatic connection management between the **Source** and it's registered **Listeners**, exception handling for **Listener** callback execution, asynchronous **Event** processing. 

## Features

The main design goal of this project is to provide a simple and a thread-safe way to dispatch **Events** without blocking the **Source** for a long time in multithreaded applications. In other words, the **Source** should be able to dispatch a new **Event** even if some (or all) **Listeners** are still processing the previous events. This makes the **Source** a lot more responsive than the simple, wait until all **Listeners** are finished processing the last event, before dispatching a new **Event**, implementation. At the same time, this allows the **Listeners** to process different **Events** concurrently. This is achieved by each **Listener** dispatching **Event** processing tasks to a shared thread-pool when the **Source** triggers the **Listeners** **Event** handling mechanism. 

This library also provides a way of letting you know, when to start and stop your notification dispatch process with the help of the `FirstConnection` and the `LastDisconnection` callbacks. This way, you don't need to dispatch notifications when no one is listening to them.

Furthermore, this library provides a way of creating **Listeners** with different **Event** processing priorities in multi-threaded operation mode. This operation mode is enabled by compiling the library with the cmake `PRIORITY_LISTENERS` option set to `ON` and is disabled by default. With this setting on, users can create **Listeners** that have different **Event** execution priorities in the internal thread pool.

If multi-threaded **Event** processing functionality is not required (for example, when developing single-threaded applications), users may use the simpler, yet lighter **Listener** implementation by setting the cmake `MULTITHREADING` option to `OFF`. In this operation mode, enabling the cmake `PRIORITY_LISTENERS` option as well as using the priority setting in code, has no effect. 

## Third-party libraries

This project uses [Pierre-Antoine Lacaze's Sigslot](https://github.com/palacaze/sigslot) library to implement the observer functionality and [Barak Shoshany's BS::thread_pool](https://github.com/bshoshany/thread-pool) library to process events asynchronicity as well as [Google's GTest](https://github.com/google/googletest) framework for unit test implementation.

To hide away the implementation details of [Sigslot](https://github.com/palacaze/sigslot) and [BS::thread_pool](https://github.com/bshoshany/thread-pool) libraries, [PImpl](https://en.cppreference.com/w/cpp/language/pimpl.html) and [Type Erasure](https://www.modernescpp.com/index.php/type-erasure/) techniques were used for both **Listener** and **Source** implementation details. This provides full decoupling between the exposed header files and these libraries at the cost of added complexity in implementation and testing scenarios.

[GTest](https://github.com/google/googletest) libraries are only used when compiling the source files with the CMake `RUN_TESTS` options set to `ON`. Installed targets do not link to, or export any symbols from any of the [GTest](https://github.com/google/googletest) libraries.
