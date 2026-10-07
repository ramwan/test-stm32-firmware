import serial
import sys
import time

import commands
import message_types as mt
import term_manipulator as tm

port = 'COM5'
baud_rate = 9600
gcode_file = []
current_line = 0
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
    startup_message = f"unable to connect to {port}"

def loop(ser):
    global gcode_file

    with tm.Buffer(startup_message=startup_message) as buffer:
        while True and not buffer.exit:
            s = buffer.read_line()
            buffer.render()
            if s is None or s == '':
                continue
            
            if s == 'clear':
                buffer.set_input_start_cursor_position(1)    
                buffer.set_cursor_position(1, 1)
                buffer.clear_after_cursor()
                buffer.clear_user_input()
                buffer.render()
                continue
            elif s == 'help':
                out = 'Commands:'
                names = sorted(list(commands.command_name.keys()))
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

                buffer.output_line(out)
                continue
            elif s.startswith('print_gcode_file'):
                # TODO: respect start/stop line number parameters
                if len(gcode_file) == 0:
                    buffer.output_line("[no gcode file read]")
                else:
                    for line in gcode_file:
                        buffer.output_line(line)
                continue
            elif s.startswith('read_gcode_file'):
                s = s.split(maxsplit=1)[1]
                with open(s, mode='r', encoding='utf-8') as f:
                    gcode_file = f.read().split('\n')
                    buffer.output_line(f'read {s}')
                continue

            m = mt.string_to_message_object(s)
            if ser is None:
                buffer.output_line(f'x ------> ({m})')
                continue
            
            w = ser.write(m.as_message())
            print(f'------> ({w})', end='')
            if m is None:
                print(m)
                continue
            else:
                print(m.as_message())

            result = bytes()
            while len(result) == 0:
                result = ser.read(size=m.expected_reply_size()+1)
            print(f'<------ ({len(result)}) {result}')
            print(mt.message_bytes_to_object(result))
            print()
            
        print("exiting...")
        exit()

loop(ser)