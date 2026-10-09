import serial
import sys
import time

import commands
import message_types as mt
import terminal_manager as tm

port = 'COM7'
baud_rate = 38400
ser = None
startup_message = "Initialised."

# Allow this program to read instructions from a script file rather than stdin.
script = []
script_line = 0

try:
    ser = serial.Serial(port=port, baudrate=baud_rate, timeout=0, parity=serial.PARITY_NONE, bytesize=serial.EIGHTBITS,
                        stopbits=serial.STOPBITS_ONE)
    # Wait for and read our startup message.
    # result = bytes()
    # while True:
        # b = ser.read()
        # if len(b) == 0 and len(result) > 0:
            # break
        # result += b
    # startup_message = result
except serial.SerialException:
    startup_message = f'unable to connect to {port}, running in "echo" mode'

if len(sys.argv) > 1:
    startup_message += f', reading commands from {sys.argv[1]}'
    with open(sys.argv[1], 'r') as f:
        script = f.read().split('\n')

# Loop
with tm.TerminalManager(list(commands.command_name), list(mt.message_name_to_value.keys()),
                commands.command_name_to_params, mt.message_name_to_params,
                startup_message=startup_message) as tmanager:
    def serial_handle_message(s: str):
        m = mt.string_to_message_object(s)
        if ser is None:
            tmanager.output_line(f'(echo) ------> ({m})')
            return None
        
        w = ser.write(m.as_message())
        tmanager.output_line(f'------> ({w})', end='')
        if m is None:
            tmanager.output_line(m)
            return None
        else:
            tmanager.output_line(str(m.as_message()))

        result = bytes()
        expected_reply_size = m.expected_reply_size() + 1
        while len(result) != expected_reply_size:
            tmanager.output_line(f'{str(result)}...')
            result += ser.read(size=expected_reply_size)
            time.sleep(0.1)

        tmanager.output_line(f'<------ ({len(result)}) {str(result)}')

        msg = mt.message_bytes_to_object(result)
        tmanager.output_line(str(msg))
        return msg

    commands.set_serial_cb(serial_handle_message)
    commands.set_terminal_manager(tmanager)
    while not tmanager.exit:
        s = ''
        if len(script) > 0:
            if script_line < len(script):
                s = tmanager.put_line(script[script_line])
            else:
                s = tmanager.put_line('')
            script_line += 1
        else:
            s = tmanager.read_line()

        tmanager.render()
        if s is None or s == '':
            continue
        
        if commands.parse_command(s):
            continue

        serial_handle_message(s)
        
    tmanager.output_line("exiting...")
