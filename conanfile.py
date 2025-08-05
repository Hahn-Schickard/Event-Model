from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.files import load, copy, collect_libs
from conan.tools.cmake import cmake_layout, CMake, CMakeToolchain
import re
import os


def to_camel_case(input: str):
    words = input.replace("_", " ").split()
    return '_'.join(word.capitalize() for word in words)


class PackageConan(ConanFile):
    # @+ START USER META CONFIG
    license = "Apache 2.0"
    description = "Provides a generic observer pattern implementation"
    topics = ("pattern", "event model", "observer",
              "listener", "multithreaded", "cpp17")
    settings = "os", "compiler", "build_type", "arch"
    options = {"shared": [True, False],
               "fPIC": [True, False],
               "multithreading": [True, False],
               "priority_listeners": [True, False]}
    default_options = {"shared": True,
                       "fPIC": True,
                       "multithreading": True,
                       "priority_listeners": False}
    default_user = "Hahn-Schickard"
    # @- END USER META CONFIG
    exports_sources = [
        "cmake*",
        "includes*",
        "sources*",
        "CMakeLists.txt",
        "conanfile.py",
        # @+ START USER EXPORTS
        # @- END USER EXPORTS
    ]
    generators = "CMakeDeps"
    package_type = "library"
    short_paths = True

    @property
    def cwd(self):
        return os.path.dirname(os.path.realpath(__file__))

    def set_name(self):
        content = load(self, path=os.path.join(self.cwd, 'CMakeLists.txt'))
        name = re.search('set\(THIS (.*)\)', content).group(1)
        self.name = name.strip().lower()

    def validate(self):
        if self.settings.compiler.get_safe("cppstd"):
            check_min_cppstd(self, "17")

    def requirements(self):
        # @+ START USER REQUIREMENTS
        pass
        # @- END USER REQUIREMENTS

    def build_requirements(self):
        self.test_requires("gtest/[~1.16]")
        self.requires("sigslot/1.2.2",
                      visible=False
                      )
        if self.options.multithreading:
            self.requires("bshoshany-thread-pool/5.0.0",
                          visible=False
                          )

    def configure(self):
        # @+ START USER REQUIREMENTS OPTION CONFIGURATION
        self.options["gtest/*"].shared = True
        # @- END USER REQUIREMENTS OPTION CONFIGURATION

    def layout(self):
        cmake_layout(self)

    def config_options(self):
        if self.settings.os == 'Windows':
            del self.options.fPIC

    def generate(self):
        tc = CMakeToolchain(self)
        tc.variables['STATIC_CODE_ANALYSIS'] = False
        tc.variables['RUN_TESTS'] = False
        tc.variables['COVERAGE_TRACKING'] = False
        tc.variables['CMAKE_CONAN'] = False
        # @+ START USER CMAKE OPTIONS
        tc.variables['MULTITHREADING'] = self.options.multithreading
        tc.variables['PRIORITY_LISTENERS'] = self.options.priority_listeners
        # @- END USER CMAKE OPTIONS
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()
        copy(self, pattern='LICENSE', dst='licenses', src=self.cwd)
        copy(self, pattern='NOTICE', dst='licenses', src=self.cwd)
        copy(self, pattern='AUTHORS', dst='licenses', src=self.cwd)

    def package_info(self):
        self.cpp_info.libs = ['Event_Model_ThreadPool',
                              'Event_Model_MT'] if self.options.multithreading else ['Event_Model_ST']
        self.cpp_info.set_property("cmake_find_mode", "both")
        # @+ START USER DEFINES
        if self.options.multithreading:
            self.cpp_info.defines.append(
                "__EVENT_MODEL_MULTITHREADED_CXX_17_6DF4")
        if self.options.priority_listeners:
            self.cpp_info.defines.append(
                "__EVENT_MODEL_PRIORITY_QUEUE_CXX_17_7ADD")
        project_name = to_camel_case(self.name)
        # @- END USER DEFINES
        self.cpp_info.set_property("cmake_file_name", project_name)
        cmake_target_name = project_name + "::" + project_name
        self.cpp_info.set_property("cmake_target_name", cmake_target_name)
