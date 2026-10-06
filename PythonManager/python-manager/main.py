import serial
import sys
import time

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

    buffer = tm.Buffer(startup_message=startup_message)
    while True and not buffer.exit:
        try:
            s = buffer.read_line()
            buffer.render()
            if s is None or s == '':
                continue
            
            if s == 'clear_buffer':
                ser.reset_input_buffer()
                continue
            elif s == '?' or s == 'help':
                print('Commands:')
                print('clear_buffer')
                print('? (help)')
                print('read')

                print('Messages:')
                names = sorted(mt.message_name_to_value)
                for n in names:
                    if n == "Unknown":
                        continue
                    print(n)
                continue
            elif s.startswith('read'):
                s = s.split()[1]
                with open(s, mode='r', encoding='utf-8') as f:
                    gcode_file = f.read().split('\n')
                    print(gcode_file)
                continue

            m = mt.string_to_message_object(s)
            if ser is None:
                print(f'x------> ({m})')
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
        except EOFError:
            print("exiting...")
            exit()

loop(ser)