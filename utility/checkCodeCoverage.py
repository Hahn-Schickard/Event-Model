import subprocess
import os
import shutil
import argparse
import sys
import utilities
from ReturnCode import ReturnCode


def read_ignore_list(filename: str):
    if os.path.isfile(filename):
        with open(filename, 'r', encoding='utf-8') as file:
            ignore_list = file.readlines()
            ignore_list = [ignore_pattern.strip()
                           for ignore_pattern in ignore_list]
        return ignore_list
    else:
        utilities.logging_handler(ReturnCode.FILE_NOT_FOUND, filename)


def clean_directory(directory):
    if os.path.exists(directory):
        shutil.rmtree(directory, ignore_errors=True)
    os.mkdir(directory)


def remove_ignore_pattern(ignore_list, name, output_file, return_error):
    status = False
    try:
        for ignore_pattern in ignore_list:
            print("Ignoring filenames that fit: ", ignore_pattern, "pattern!")
            remove_ignored_files_output = subprocess.run([name, "--remove", output_file,
                                                          ignore_pattern, "-o", output_file], capture_output=True,
                                                         text=True)
            return_error += remove_ignored_files_output.stderr
            status = True
    except subprocess.CalledProcessError:
        utilities.logging_handler(ReturnCode.ERROR, return_error)
    return status


def generate_coverage_report(name: str, build_directory: str):
    status = False
    if utilities.is_installed(name):
        try:
            return_error = ""
            current_file_loc = os.path.dirname(os.path.realpath(__file__))
            workspace_name = os.path.join(
                current_file_loc, "..", "code_coverage_report")
            output_file = os.path.join(workspace_name, "code_coverage.info")
            clean_directory(workspace_name)
            generate_covergae_file_output = subprocess.run([name, "--directory", build_directory, "--capture", "--output-file",
                                                            output_file, "-rc", "lcov_branch_coverage=1"], capture_output=True, text=True)
            return_error += generate_covergae_file_output.stderr
            ignore_list = read_ignore_list(
                current_file_loc + "/Coverage_Ignores.txt")
            if remove_ignore_pattern(ignore_list, name,
                                     output_file, return_error):
                print_code_coverage_results_output = subprocess.run(
                    [name, "--list", output_file], capture_output=True, text=True)
                if print_code_coverage_results_output.stdout:
                    print(print_code_coverage_results_output.stdout)
                    return_error += print_code_coverage_results_output.stderr
                    generate_coverage_result_website_output = subprocess.run(["genhtml", output_file, "--branch-coverage",
                                                                              "--output-directory", workspace_name + "/"], capture_output=True, text=True)
                    return_error += generate_coverage_result_website_output.stderr
                    utilities.logging_handler(
                        ReturnCode.OK, "Program executed without errors")
                    status = True
                else:
                    utilities.logging_handler(
                        ReturnCode.ERROR, "Code coverage output is empty")
            else:
                utilities.logging_handler(
                    ReturnCode.ERROR, "Cant remove ignore pattern")
        except subprocess.CalledProcessError:
            utilities.logging_handler(ReturnCode.ERROR, return_error)
    else:
        utilities.logging_handler(ReturnCode.PROGRAM_NOT_INSTALLED, name)
    return status


def run_target(runnable: bool, target: str, arguments: list):
    status = False
    if runnable:
        try:
            cmd_list = [target]
            for argument in arguments:
                cmd_list.append(argument)
            run_target_output = subprocess.run(
                cmd_list, capture_output=True, text=True)
            utilities.logging_handler(ReturnCode.OK, "Everything worked fine")
            status = True
        except subprocess.CalledProcessError:
            utilities.logging_handler(
                ReturnCode.ERROR, run_target_output.stderr)
        except FileNotFoundError:
            utilities.logging_handler(ReturnCode.FILE_NOT_FOUND, target)
    return status


def to_bool(value):
    valid = {'true': True, 't': True, '1': True,
             'false': False, 'f': False, '0': False}

    if isinstance(value, bool):
        return value

    if not isinstance(value, str):
        raise ValueError('invalid letter for boolean. Not a string.')

    lower_value = value.lower()
    if lower_value in valid:
        return valid[lower_value]
    else:
        raise ValueError('invalid letter for boolean: "%s"' % value)


def do_code_coverage():
    status = False
    if run_target(to_bool(args.runnable), args.target, args.arguments):
        if generate_coverage_report("lcov", args.build_directory):
            status = True
    return status


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Arguments to use")
    parser.add_argument("runnable", help="set to True if a given target is runnable",
                        type=str)
    parser.add_argument("target", help="full path to the binary target that will be analyzed",
                        type=str)
    parser.add_argument("build_directory", help="the build directory for lcov",
                        type=str)
    parser.add_argument('arguments', nargs='?', default=[],
                        help="add an argument to the list of arguments, that are used by the target binary")
    args = parser.parse_args()

    if not do_code_coverage():
        sys.exit(1)
