# Changelog
## [0.5.0] - not released
### Added
 - compiler hardening settings
 - UML Class Diagrams
 - installation documentation
 - architecture documentation
 - advanced usage documentation
 - sigslot v1.2.2 as an invisible dependency
 - bshoshany-thread-pool v5.0.0 as an invisible dependency
 - Cmake `MULTITHREADING` option
 - conan `multithreading` option
 - Cmake `PRIORITY_LISTENERS` option
 - conan `priority_listeners` option
 - `Event_Model::Connection` pure virtual class
 - `Event_Model::ConnectionPtr` `std::shared_ptr` alias
 - `Event_Model::SourceInterface` pure virtual class
 - `Event_Model::SourceInterfacePtr` `std::shared_ptr` alias
 - `Event_Model::details::TypeErasedCallback` pure virtual class
 - `Event_Model::details::TypeErasedCallbackPtr` `std::unique_ptr` alias
 - `Event_Model::details::DecoupledSource` pure virtual class
 - `Event_Model::details::DecoupledSourcePtr` `std::unique_ptr` alias
 - `Event_Model::details::SourceCallback` class
 - `Event_Model::EmptyCallback` exception
 - `Event_Model::EmptyEventValue` exception
 - `Event_Model::Source` class
 - `Event_Model::SourcePtr` `std::shared_ptr` alias
 - `Event_Model::SourceNotInstantiated` exception
 - `Event_Model::CallbackNotAvailable` exception
 - `Event_Model::Listener` class
 - `Event_Model::ListenerPtr` `std::shared_ptr` alias
 - `Event_Model::details::SimpleListener` class
 - `Event_Model::details::EventProcessor` pure virtual class
 - `Event_Model::details::EventProcessorPtr` `std::unique_ptr` alias
 - `Event_Model::details::AsyncListenerCallback` class
 - `Event_Model::details::AsyncListener` class
 - `Event_Model::makeListener()` function 
 - `Event_Model::details::SigSlotConnection` class
 - `Event_Model::details::SigSlotSource` class
 - `Event_Model::details::CallableConvertible` class
 - `Event_Model::details::EventProcessorImpl` class
 - `Simple_Thread_Pool::ExecutorNotInstantiated` exception
 - `Simple_Thread_Pool::EmptyTaskCallable` exception
 - `Simple_Thread_Pool::TypeErasedCallable` pure virtual class
 - `Simple_Thread_Pool::TEC` `Simple_Thread_Pool::TypeErasedCallable` class alias
 - `Simple_Thread_Pool::TypeErasedCallablePtr` `std::unique_ptr` alias
 - `Simple_Thread_Pool::TEC_Ptr` `Simple_Thread_Pool::TypeErasedCallablePtr` alias
 - `Simple_Thread_Pool::Manager` class
 - `Simple_Thread_Pool::Manager::ExecutorInterface` class
 - `Simple_Thread_Pool::Manager::ExecutorPtr` `std::unique_ptr` alias
 - `Simple_Thread_Pool::details::BSExecutor` class

### Changed
 - package type from header-only to library
 - documentation intro
 - basic usage documentation
 - Doxygen style
 - gtest to be explicitly built as shared dependency 

### Removed
 - stoppable dependency
 - threadsafe_containers dependency
 - conan `Multithreading` option
 - `EventSourceInterface` class
 - `EventListenerInterface` class
 - `EventSource` class
 - `AsyncEventSource` class
 - `EventSourceIsNotInstantiated` exception
 - `CalledBaseHandleEventImplementation` exception
 - `HandleEventCallback` callable alias
 - `EventSourceInterfacePtr` alias
 - `EventSourcePtr` alias
 - `AsyncEventSourcePtr` alias

## [0.4.1] - 2025.05.23
### Changed
 - gtest to v1.16
 - package recipe to `header-libray`

## [0.4.0] - 2024.08.27
### Changed
 - threadsafe_containers dependency to v0.9

## [0.3.10] - 2024.08.05
 - windows support

### Removed
 - `FIND_INSTALLED_DEPENDENCIES` macro from root `CMakeLists.txt`
 - `WRITE_PKG_CONFIG_IN_FILE` macro from root `CMakeLists.txt`

## [0.3.9] - 2023.07.28 
### Added 
 - example uses in documentation

### Removed
 - code coverage hooks from conan package

## [0.3.8] - 2023.07.20
### Changed
 - conan recipe to use conan v2 syntax
 - CMake requirement to 3.24
 - conan cmake integration to use conan v2 engine
 - `EventListenerInterface::ExceptionHandler` to accept `const std::exception_ptr&` by default 

## [0.3.7] - 2023.06.28
### Changed
 - Threadsafe_Containers dependency to fuzzy v0.8

## [0.3.6] - 2023.03.31
### Changed
 - Threadsafe_Containers dependency to fuzzy v0.7

## [0.3.5] - 2022.11.16
### Changed
 - conan packaging recipe
 - gtest dependency to fuzzy v1.11
 - Threadsafe_Containers dependency to fuzzy v0.6
 - Stoppable dependency to fuzzy v0.2

## [0.3.4] - 2022.09.29
### Changed
 - Threadsafe_Containers to v0.6.0
 - Contribution guide
 - code formatting rules

## [0.3.3] - 2022.03.24
### Changed
 - CHANGELOG to use markdown encoding
 - `attach()` and `detach()` methods access specifier for `EventSourceInterface`; `EventSource` and `AsyncEventSource` to protected
 - `hasListeners()` and `currentListenerCount()` methods access specifier for `EventSourceInterface`; `EventSource` and `AsyncEventSource` to public

## [0.3.2] - 2022.02.08
### Changed
 - Threadsafe_Containers to v0.5.0
 - `AsyncEventSource` sync `mutex` and `event_no` into `Threadsafe::Resource<size_t> next_event_no`
 - `EventSource` ctor to use `EventSourceInterface` ctor
 - `AsyncEventSource` ctor to use `EventSourceInterface` ctor
 - Stoppable to v0.2.3

### Added
 - `bool hasListeners()` to `EventListenerInterface` and it's implementations
 - `size_t currentListenerCount()` to `EventListenerInterface` and it's implementations
 - `ExceptionHandler` functor to EventSourceInterface
 - parametrized `EventSourceInterface` ctor to accept exception handler 
 - default virtual `EventSourceInterface` dtor
 - NOLINT markers for GTest macros
 
### Fixed
 - missing <thread> include in conan/test_package/example.cpp
 - missing <thread> include in main.cpp
 - missing <thread> include in AsyncEventSourceTests.cc
 - namining convention for main.cpp
 - namining convention for AsyncEventSourceTests.cc
 - namining convention for EvenntListenerTests.cc
 - namining convention for EvenntSourceTests.cc

## [0.3.1] - 2021.10.11
### Added 
 - `ExceptionHandler` to synced `EventSource`

## [0.3.0] - 2021.07.02
### Added
 - Threadsafe_Containers v0.3.1 dependency 
 - event id counter to `AsyncEventSource`, to enable ordered event dispatching
 - `CalledBaseHandleEventImplementation` exception to `EventListenerInterface` 
 - `canNotifyAListener` test case to `AsyncEventSourceTests` suite
 - `notifiesOnlyLivingListener` test case to `AsyncEventSourceTests` suite
 - `canNotify2Listeners` test case to `AsyncEventSourceTests` suite
 - `canNotify3Listeners` test case to `AsyncEventSourceTests` suite
 - `canHandleExceptions` test case to `AsyncEventSourceTests` suite
 - `canHandleExceptionAndNormalEvent` test case to `AsyncEventSourceTests` suite
 - `throwsExceptionOnBaseEventCall` test case to `EventListenerTests` suite
 - run-clang-format.py utility 
 - run-clang-tidy.py utility

### Changed 
 - Stoppable to v0.2.2
 - `AsyncEventSource` to use `Threadsafe::UnorderedMap`
 - `ThreadSafeCallback` to be encapsulated by `AsyncEventSource`
 - `EventSourceInterface::attach()` and `EventSourceInterface::detach()` access specifiers to private
 - `EventListenerInterface` to be a friend of `EventSourceInterface` to allow access to `attach()` and `detach()` within the `EventListenerInterface`
 - `AsyncEventSource::attach()` and `AsyncEventSource::detach()` access specifiers to private
 - `EventSource::attach()` and `EventSource::detach()` access specifiers to private
 - `ExceptionHandler` functor footprint to use `std::exception_ptr` instead of `const std::exception &`
 - utility scripts to use latest changes from Cpp Project Template   

### Removed
 - internal `JobHandler` implementation

## [0.2.1] - 2021.04.07
### Removed
 - coverage analysis for unit_tests
 - coverage analysis for runner
 - Threadsafe_Containers dependency 
 
### Changed 
 - `EventSourceInterface` to store `shared_ptr<HandleEventCallback<EventType>>` instead of `<HandleEventCallback<EventType>`
 - `EventListeners` to attach a `shared_ptr<HandleEventCallback<EventType>>`
 - `AsyncEventSource` to pass a `weak_ptr<HandleEventCallback<EventType>>` to `std::async`
 - `JobsHandler` to handle `std::future` instead of `std::thread`
 - README.md to host example usage and link to conan wiki article
 - Doxyfile to add basic_usage.md 
 - `AsyncEventSourceTests` to stop premature EventListener destruction
 - main.md to contain correct project description

### Added
 - basic_usage.md to explain basic example

## [0.2.0] - 2021.04.01
### Changed
 - include path to resolve potential header inclusion conflicts
 - `EventListeners` to throw `EventSourceIsNotInstantiated` instead of `std::invalid_argument`
 - `EventSourceInterface` attach call to use a callback instead of `EventListener` pointer and return an id for the attached callback
 - `EventListeners` to bind `handleEvent()` method to a callback and attach it instead of this pointer
 - `EventSourceInterface` detach method to use a callback id instead of this pointer

### Removed
 - Event_Model.hpp

### Added 
 - EventSourceInterface.hpp to manage `Listeners`
 - EventListenerInterface.hpp to automatically attach to a given `EventSource` on construction
 - EventSource.hpp to notify attached listeners one after another
 - AsyncEventSource.hpp to notify attached listeners in async manner (each handleEvent call is run in a seperate thread)
 - JobHandler.hpp to handle thread cleanup
 - CMake option to build without Multithreading being enabled
 - Example main.cpp to showcase the usage
 - Valgrind usage to check for memory leaks
 - AsyncEventSourceTests.cc to test async notify calls for event calls and thrown exceptions

## [0.1.0] - 2020.09.29
### Added 
 - Event_Model declaration
 - unit tests
 - conan packaging
 - conan package integration test
 - documentation
 - LICENSE and NOTICE files
 - Contributing guide 
 - Authors
