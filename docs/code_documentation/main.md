# Event Model Pattern
## Brief description

Provides a generic, header only event consumer-producer pattern implementation for both synchronous and asynchronous Event generators. 

## Features

* Header-only library implementation;
* Templated virtual base classes, allowing for vast flexibility;
* Thread-safe asynchronous event generator;
* Ability to easily expand `EventSource` and `EventListener` functionality by using Decorator Pattern.

### Required dependencies
* [Python 3.7](https://www.python.org/downloads/release/python-370/)
* [conan](https://docs.conan.io/en/latest/installation.html)