import subprocess
import os
import argparse
import sys
import utilities
from ReturnCode import ReturnCode


def file_exists(name: str):
    if os.path.isfile(name):
        return True
    else:
        utilities.logging_handler(ReturnCode.FILE_NOT_FOUND, name)


def log_output(message: str, filename: str):
    if os.path.isfile(filename):
        os.remove(filename)
    with open(filename, "w", encoding="utf-8") as file:
        utilities.logging_handler(ReturnCode.OK, "\n" + message)
        file.write(message)


def count_errors(error_msg: str, error_beggining_marker: str, error_end_marker: str):
    error_marker_beginning = error_msg.find(error_beggining_marker) + len(error_beggining_marker)
    error_marker_end = error_msg.find(error_end_marker)
    return int(error_msg[error_marker_beginning:error_marker_end])


def run_memory_analysis(analyzer: str, settings: list, error_beggining_marker: str, error_end_marker: str, target: str, arguments: list):
    status = False
    if utilities.is_installed(analyzer):
        if file_exists(target):
            try:
                cmd_list = [analyzer]
                for setting in settings:
                    cmd_list.append(setting)
                cmd_list.append(target)
                for argument in arguments:
                    cmd_list.append(argument)
                run_memory_analysis_output = subprocess.run(cmd_list, capture_output=True, text=True)
                error_msg = run_memory_analysis_output.stderr
                log_output(error_msg, analyzer+"-results.log")
                error_count = count_errors(error_msg, error_beggining_marker, error_end_marker)
                if error_count > 0:
                    utilities.logging_handler(ReturnCode.ERROR, analyzer + " found " + str(error_count) + " errors!")
                utilities.logging_handler(ReturnCode.OK, "Program executed without errors")
                status = True
            except subprocess.CalledProcessError:
                utilities.logging_handler(ReturnCode.ERROR, error_msg)
        else:
            utilities.logging_handler(ReturnCode.FILE_NOT_FOUND, target)
    else:
        utilities.logging_handler(ReturnCode.PROGRAM_NOT_INSTALLED, analyzer)
    return status



if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Arguments to use")
    parser.add_argument("target", help="full path to the binary target that will be analyzed", type=str)
    parser.add_argument('arguments', nargs='?', default=[],
                        help="add an argument to the list of arguments, that are used by the target binary")
    args = parser.parse_args()

    print("Runing memory analysis with valgrind for target: ", args.target, " with argument list:", args.arguments)

    if not run_memory_analysis("valgrind", ["--leak-check=full", "--show-leak-kinds=all", "--track-origins=yes", "--verbose"],
                        "ERROR SUMMARY: ", "errors", args.target, args.arguments):
        sys.exit(1)
