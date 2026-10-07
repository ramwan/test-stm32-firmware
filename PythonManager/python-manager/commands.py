import time

import message_types as mt
import terminal_manager as tm
import tokenise

__terminal_manager__ = None
__gcode_file__ = []
__serial_cb__ = None

command_name = [
    'clear',
    'exit',
    'help',
    'print_gcode_file',
    'read_gcode_file',
    'sleep',
    'upload_gcode_file'
]

def clear(args):
    __terminal_manager__.set_input_start_cursor_row(1)    
    __terminal_manager__.set_cursor_position(1, 1)
    __terminal_manager__.clear_after_cursor()
    __terminal_manager__.clear_user_input()
    __terminal_manager__.render()

def exit(args):
    __terminal_manager__.set_exit()

def help(args):
    out = 'Commands:'
    names = sorted(list(command_name))
    for name in names:
        out += f' {name},'
    out = out[:-1]

    out += '\nMessages:'
    names = sorted(mt.message_name_to_value)
    for name in names:
        if name == "Unknown":
            continue
        out += f' {name},'
    out = out[:-1]

    __terminal_manager__.output_line(out)

def print_gcode_file(args):
    start = 0
    stop = len(__gcode_file__)
    if len(args) > 1:
        for arg in args[1:]:
            splits = arg.split('=')
            if splits[0] == "start":
                start = int(splits[1])
            elif splits[0] == "stop":
                stop = int(splits[1])
            else:
                __terminal_manager__.output_line(f'unknown argument: ({arg})')

    if len(__gcode_file__) == 0:
        __terminal_manager__.output_line('[no gcode file read]')
    else:
        for line in __gcode_file__[start:stop]:
            __terminal_manager__.output_line(line)

def read_gcode_file(args):
    global __gcode_file__
    if len(args) == 1:
        __terminal_manager__.output_line(f'incorrect parameters: {command_name_to_params["read_gcode_file"]}, got ({{}})')
        return
    if len(args) != 2:
        __terminal_manager__.output_line(f'incorrect parameters: {command_name_to_params["read_gcode_file"]}, got ({args[1]})')
        return

    try:
        with open(args[1], mode='r', encoding='utf-8') as f:
            __gcode_file__ = f.read().split('\n')
            __terminal_manager__.output_line(f'read {args[1]}')
    except FileNotFoundError as e:
        __terminal_manager__.output_line(str(e))

def sleep(args):
    time.sleep(float(args[1]))

def upload_gcode_file(args):
    global __gcode_file__
    global __serial_cb__

    if len(__gcode_file__) == 0:
        __terminal_manager__.output_line('no gcode file read')
        return

    abs_idx = 0
    while abs_idx < len(__gcode_file__):
        # res = __serial_cb__('Gcode_Capacity') # Gcode_Capacity_Reply
        res = mt.string_to_message_object('Gcode_Capacity_Reply capacity=16')
        __terminal_manager__.output_line(str(res))
        idx = 0
        while idx < res.capacity and abs_idx < len(__gcode_file__):
            # line_res = __serial_cb__(f'Gcode_Line line="{__gcode_file__[abs_idx]}"')
            line_res = mt.string_to_message_object('Gcode_Line_Reply parse_status=0')
            __terminal_manager__.output_line(f'Gcode_Line line="{__gcode_file__[abs_idx]}"')
            idx += 1
            abs_idx += 1
        time.sleep(0.1)
        

commands = {
    'clear': clear,
    'exit': exit,
    'help': help,
    'print_gcode_file': print_gcode_file,
    'read_gcode_file': read_gcode_file,
    'sleep': sleep,
    'upload_gcode_file': upload_gcode_file
}

######################################################################################

def set_serial_cb(cb):
    global __serial_cb__
    __serial_cb__ = cb

def set_terminal_manager(term_manager: tm.TerminalManager):
    global __terminal_manager__
    __terminal_manager__ = term_manager

command_name_to_params = {
    'clear': 'N/A',
    'exit': 'N/A',
    'help': 'N/A',
    'print_gcode_file': '[optional]start(:uint) [optional]stop(:uint)',
    'read_gcode_file': '(:string)',
    'sleep': '(:float)',
    'upload_gcode_File': 'N/A'
}

######################################################################################

"""
Returns a bool indicating whether a command was parsed.
"""
def parse_command(s: str) -> bool:
    global __gcode_file__

    parts = tokenise.tokenise_parameters(s)
    if parts[0] in commands:
        commands[parts[0]](parts)
        return True

    return False