import serial
import time
import threading

import message_types as mt

port = "COM5"
baud_rate = 9600

try:
    ser = serial.Serial(port, baud_rate, timeout=0)

    # Read our startup message.
    result = bytes()
    while True:
        b = ser.read()
        if len(b) == 0 and len(result) > 0:
            break
        result += b
    print(result)

    while True:
        try:
            s = input(">> ")
            if s == "clear_buffer":
                ser.reset_input_buffer()
                continue

            m = mt.string_to_message_object(s)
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
except serial.SerialException:
    print(f"unable to connect to {port}")
    exit()