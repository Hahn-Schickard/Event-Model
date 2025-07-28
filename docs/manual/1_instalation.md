# Installation

This project utilizes the [conan package manager](https://conan.io/) to manage third-party libraries as dependencies as well as provide the install targets of this project as a packaged library. 

[Sigslot](https://github.com/palacaze/sigslot) and [BS::thread_pool](https://github.com/bshoshany/thread-pool) libraries are marked as [invisible](https://docs.conan.io/2/reference/conanfile/methods/requirements.html#visible) dependencies in conan `build_requirements` section, to reduce the possibility of downstream dependency version collisions.

## Hahn-Schickard Conan repository

The precompiled package and it's recipe can be accessed from Hahn-Schickard conan repository. If you do not haver it in your conan remotes list, you can add it with the following command:

```bash
conan remote add hahn-schickard https://conan-repo.hahn-schickard.de/artifactory/api/conan/hs-artifactory
```

In case you are trying to download a non public version, you will need to authenticate with Hahn-Schickard conan credentials. 

<div class="tabbed">
- <b class="tab-title">conan v1.x</b>
    ```bash
    conan user -p <PASSWORD or API_KEY> -r hahn-schickard <USERNAME>
    ```

- <b class="tab-title">conan v2.x</b>
    ```bash
    conan remote auth hahn-schickard
    ```

</div>

If you do not possess Hahn-Schickard conan user account, please contact Hahn-Schickard to discuss the possibility of getting one.

## Creating the conan package locally
In case you do not want to use the Hahn-Schickard conan repository and have access to the source files, you can create the package locally. 
To do so, run the following command in project root directory

<div class="tabbed">
- <b class="tab-title">conan v1.x</b>
    ```bash
    conan create . ${VERSION}@${USER}/${CHANEL} --build=missing
    ```

- <b class="tab-title">conan v2.x</b>
    ```bash
    conan create . --version=${VERSION} --user=${USER} --channel=${CHANEL} --build=missing
    ```

</div>

## Package options

When using this library as a conan package, users can configure the `MULTITHREADING` and `PRIORITY_LISTENERS` as well as [`BUILD_SHARED_LIBS`](https://cmake.org/cmake/help/latest/variable/BUILD_SHARED_LIBS.html) and [`POSITION_INDEPENDENT_CODE`](https://cmake.org/cmake/help/latest/prop_tgt/POSITION_INDEPENDENT_CODE.html#prop_tgt:POSITION_INDEPENDENT_CODE) cmake options via conan:

<div class="tabbed">
- <b class="tab-title">conanfile.txt</b>
    ```
    [requires]
    event_model/[~1.0]

    [options]
    event_model/*:shared = True
    event_model/*:fPIC = True
    event_model/*:multithreading = True
    event_model/*:priority_listeners = True
    ```

    For more information see `conanfile.txt` [options](https://docs.conan.io/2/reference/conanfile_txt.html#options) documentation

- <b class="tab-title">conanfile.py</b>
    ```python
    from conan import ConanFile
    from conan.tools.cmake import cmake_layout

    class PackageConan(ConanFile):
        settings = "os", "compiler", "build_type", "arch"
        generators = "CMakeDeps", "CMakeToolchain"

        def requirements(self):
            self.requires("event_model/[~1.0]")

        def configure(self):    
            self.options["event_model"].shared = True
            self.options["event_model"].fPIC = True
            self.options["event_model"].multithreading = True
            self.options["event_model"].priority_listeners = True

        def layout(self):
            cmake_layout(self)
    ```

    For more information see `conanfile.py` [configure()](https://docs.conan.io/2/reference/conanfile/methods/configure.html) documentation
    
</div>
