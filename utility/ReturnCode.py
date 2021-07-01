from enum import Enum


class ReturnCode(Enum):

    def __init__(self, logging_level: str, id: int, explanation: str):
        self.logging_level = logging_level
        self.id = id
        self.explanation = explanation

    OK = 'CODE', 0, "Info:"
    PROGRAM_NOT_INSTALLED = 'ERROR', 1, "Please install:"
    FILE_NOT_FOUND = 'ERROR', 2, "There is no file with the name:"
    ERROR = 'ERROR', 3, "An error occured while running:"
    DIRECTORY_ERROR = 'Error', 4, "Empty or nonexistent Directory:"

