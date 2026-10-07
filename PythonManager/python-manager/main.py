import serial
import sys
import time

import commands
import message_types as mt
import term_manipulator as tm

port = 'COM5'
baud_rate = 9600
ser = None
startup_message = ""

try:
    ser = serial.Serial(port, baud_rate, timeout=0)
    # Read our startup message.
    result = bytes()
    while True:
        b = ser.read()
        if len(b) == 0 and len(result) > 0:
            break
        result += b
    startup_message = result
except serial.SerialException:
    startup_message = f'unable to connect to {port}, running in "echo" mode'

def loop(ser):
    with tm.Buffer(list(commands.command_name), list(mt.message_name_to_value.keys()),
                   commands.command_name_to_params, mt.message_name_to_params,
                   startup_message=startup_message) as buffer:
        commands.set_buffer(buffer)

        while not buffer.exit:
            s = buffer.read_line()
            buffer.render()
            if s is None or s == '':
                continue
            
            if commands.parse_command(s):
                continue

            m = mt.string_to_message_object(s)
            if ser is None:
                buffer.output_line(f'(echo) ------> ({m})')
                continue
            
            w = ser.write(m.as_message())
            buffer.output_line(f'------> ({w})', end='')
            if m is None:
                buffer.output_line(m)
                continue
            else:
                buffer.output_line(m.as_message())

            result = bytes()
            while len(result) == 0:
                result = ser.read(size=m.expected_reply_size()+1)
            buffer.output_line(f'<------ ({len(result)}) {result}')
            buffer.output_line(mt.message_bytes_to_object(result))
            
        buffer.output_line("exiting...")

loop(ser)