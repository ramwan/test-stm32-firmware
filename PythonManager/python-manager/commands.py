command_name = {
    'clear': None,
    'help': None,
    'print_gcode_file': None,
    'read_gcode_file': None
}

class Base_Command:
    def __init__(self):
        pass
    
    @staticmethod
    def params_list() -> str:
        return 'N/A'

######################################################################################

command_name_to_params = {
    'help': 'N/A',
    'clear': 'N/A',
    'print_gcode_file': '[optional]start(:uint) [optional]stop(:uint)',
    'read_gcode_file': '(:string)'
}

######################################################################################