import os
import sys
import shutil
import markdown
import argparse
import fileinput
import re
import getProjectName
import getVersionFromTag
import utilities
from ReturnCode import ReturnCode


def generate_location(root_dir_loc, workspace_name, workspace_loc):
    status = True
    if os.path.exists(workspace_name):
        shutil.rmtree(workspace_name, ignore_errors=True)
    amalgam_template_loc = os.path.join(root_dir_loc, 'docs')
    if os.path.exists(os.path.join(amalgam_template_loc, 'code_documentation', 'html', 'index.html')):
        shutil.copytree(amalgam_template_loc, workspace_loc)
        shutil.move(os.path.join(workspace_loc, 'code_documentation', 'html'),
                    os.path.join(workspace_loc, "documentation"))
        shutil.rmtree(os.path.join(
            workspace_loc, 'code_documentation'), ignore_errors=True)
        utilities.logging_handler(ReturnCode.OK, "Everthing is working fine")
    else:
        utilities.logging_handler(ReturnCode.DIRECTORY_ERROR,
                                  os.path.join(workspace_loc, 'code_documentation', 'html'))
        status = False
    code_coverage_loc = os.path.join(root_dir_loc, 'code_coverage_report')
    if os.path.exists(code_coverage_loc):
        shutil.copytree(code_coverage_loc, os.path.join(
            workspace_loc, 'code_coverage'))
        utilities.logging_handler(ReturnCode.OK, "Everthing is working fine")
    else:
        utilities.logging_handler(
            ReturnCode.DIRECTORY_ERROR, code_coverage_loc)
        status = False
    return status


def create_about_html(root_dir_loc, workspace_loc):
    with open(os.path.join(root_dir_loc, 'README.md'), "r", encoding="utf-8") as input_file:
        text = input_file.read()
    html = markdown.markdown(text)
    with open(os.path.join(workspace_loc, 'about.html'), "w", encoding="utf-8") as output_file:
        output_file.writelines(html)


def create_header_html(workspace_loc, project_name, project_version, homepage):
    with fileinput.FileInput(os.path.join(workspace_loc, 'index.html'), inplace=True) as file:
        for line in file:
            print(line.replace("PROJECT_WEBSITE", homepage), end='')
    with fileinput.FileInput(os.path.join(workspace_loc, 'index.html'), inplace=True) as file:
        for line in file:
            print(line.replace("PROJECT_NAME", project_name), end='')
    with fileinput.FileInput(os.path.join(workspace_loc, 'index.html'), inplace=True) as file:
        for line in file:
            print(line.replace("PROJECT_VERSION", project_version), end='')


def generate_html(root_dir_loc, workspace_loc, project_name, project_version, homepage):
    status = False
    if os.path.exists(os.path.join(root_dir_loc, 'README.md')):
        create_about_html(root_dir_loc, workspace_loc)
        create_header_html(workspace_loc, project_name,
                           project_version, homepage)
        utilities.logging_handler(ReturnCode.OK, "Everthing is working fine")
        status = True
    else:
        utilities.logging_handler(ReturnCode.FILE_NOT_FOUND, "README.md")
    return status


def get_code_coverage_percent(workspace_loc):
    with open(os.path.join(workspace_loc, 'code_coverage', 'index.html')) as fp:
        for i, line in enumerate(fp):
            if i == 44:
                coverage_percent = line.strip()
    coverage_percent = re.sub('<.*?>', '', coverage_percent)
    coverage_percent = re.sub(r'([.]+[\s\S]*)', '', coverage_percent)
    return coverage_percent


def print_code_coverage_percent(workspace_loc, coverage_percent):
    with fileinput.FileInput(os.path.join(workspace_loc, 'index.html'), inplace=True) as file:
        for line in file:
            print(line.replace("PERCENT", coverage_percent), end='')


def define_coverage_percent_colour(coverage_percent):
    coverage_colour = "red"
    if int(coverage_percent) > 40:
        coverage_colour = "orange"
    if int(coverage_percent) > 60:
        coverage_colour = "yellow"
    if int(coverage_percent) > 80:
        coverage_colour = "green"
    return coverage_colour


def set_coverage_percent_colour(workspace_loc, coverage_percent):
    coverage_colour = define_coverage_percent_colour(coverage_percent)
    with fileinput.FileInput(os.path.join(workspace_loc, 'index.html'), inplace=True) as file:
        for line in file:
            print(line.replace("COLOUR", coverage_colour), end='')
    utilities.logging_handler(ReturnCode.OK, "Everthing is working fine")


def generate_code_coverage_percent(workspace_loc):
    status = False
    if os.path.exists(os.path.join(workspace_loc, 'code_coverage', 'index.html')):
        coverage_percent = get_code_coverage_percent(workspace_loc)
        print_code_coverage_percent(workspace_loc, coverage_percent)
        set_coverage_percent_colour(workspace_loc, coverage_percent)
        status = True
    else:
        utilities.logging_handler(ReturnCode.FILE_NOT_FOUND, "index.html")
    return status


def generate_license_html(workspace_loc, root_dir_loc):
    with open(os.path.join(workspace_loc, 'license.html'), 'w', encoding="utf-8") as output_file:
        license_loc = os.path.join(root_dir_loc, 'LICENSE')
        if os.path.exists(license_loc):
            license = markdown.markdown(
                open(license_loc, "r", encoding="utf-8").read())
            output_file.writelines(license)
        else:
            output_file.writelines(markdown.markdown("No license"))
        notice_loc = os.path.join(root_dir_loc, 'NOTICE')
        if os.path.exists(notice_loc):
            notice = markdown.markdown(
                open(notice_loc, "r", encoding="utf-8").read())
            output_file.writelines(notice)
        else:
            output_file.writelines(markdown.markdown("No notices"))
    utilities.logging_handler(ReturnCode.OK, "Program executed without errors")


def create_amalgam_website(root_dir_loc, project_name, project_version, workspace_name, workspace_loc, homepage):
    status = False
    if generate_location(root_dir_loc, workspace_name, workspace_loc):
        if generate_html(root_dir_loc, workspace_loc, project_name, project_version, homepage):
            if generate_code_coverage_percent(workspace_loc):
                generate_license_html(workspace_loc, root_dir_loc)
                status = True
    return status


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Arguments to use")
    parser.add_argument("homepage", type=str, help="project homepage")
    parser.add_argument("-dv", "--dummyVersion", type=str,
                        help="Test version of the project")
    homepage = parser.parse_args().homepage
    dummy_project_version = parser.parse_args().dummyVersion

    root_dir_loc = os.path.abspath(
        os.path.join(os.path.dirname(__file__), '..'))
    project_name = getProjectName.getProjectName(root_dir_loc)
    if dummy_project_version:
        project_version = dummy_project_version
    else:
        project_version = getVersionFromTag.getVersionFromTag(True)
    workspace_name = "public"
    workspace_loc = os.path.join(root_dir_loc, workspace_name)

    if not create_amalgam_website(root_dir_loc, project_name, project_version,
                                  workspace_name, workspace_loc, homepage):
        sys.exit(1)
