command_name = {
    "clear_buffer": None,
    "help": None,
    "read": None
}

class Base_Command:
    def __init__(self):
        pass
    
    @staticmethod
    def params_list() -> str:
        return "N/A"

######################################################################################

command_name_to_params = {
    "help": "N/A",
    "clear_buffer": "N/A",
    "read": "file_name(:string)"
}

######################################################################################