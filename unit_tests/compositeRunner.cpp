#include <array>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

using namespace std;
using namespace filesystem;

int main(int, char** argv) {
  array<string, 2> test_runners = {
      "Event_Model_Single_Threaded_Tests", "Event_Model_Multi_Threaded_Tests"};
  auto exe_dir = weakly_canonical(path(argv[0])).parent_path();

  try {
    for (const auto& test_runner : test_runners) {
      auto target_path = exe_dir / test_runner;
      if (exists(target_path)) {
        cout << "Executing " << test_runner << endl;
        /*
         * In this scenario, it is okay to call system(), since:
         *  1. We are not passing commands from CLI to system()
         *  2. We are passing the full path to the executable
         *  3. We are checking if the executable exists
         *  4. Executables are built by this project, so the possibility of
         *     spoofing them is low (limited to malicious commits)
         *  5. We are only using this to execute unit tests, this code will not
         *     be packaged
         * Thus, it is safe to ignore ENV33-C warning
         *
         * @note:
         * target_path.string().c_str() is used for windows support (to avoid
         * direct casting to w_char*)
         */
        // NOLINTNEXTLINE(cert-env33-c)
        auto result = system(target_path.string().c_str());
        if (result != 0) {
          throw runtime_error(
              test_runner + " returned an error code: " + to_string(result));
        }
      } else {
        throw runtime_error(
            "Could not find " + test_runner + " in " + exe_dir.string());
      }
    }
  } catch (const exception& ex) {
    cerr << ex.what() << endl;
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}