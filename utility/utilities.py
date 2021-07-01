import subprocess
from ReturnCode import ReturnCode


def is_installed(name: str):
    try:
        subprocess.run([name, "--version"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except subprocess.CalledProcessError:
        logging_handler(ReturnCode.PROGRAM_NOT_INSTALLED, name)
    return True


def logging_handler(code: ReturnCode, message: str):
    print(code.logging_level, code.id, code.explanation, message)
