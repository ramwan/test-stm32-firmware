import json

import message_types as mt

print("-- checking Ping")
string_msg = '{"Ping": {}}'
m = mt.string_to_message_object(string_msg)
assert(str(m) == string_msg)

print("-- checking Ping_Reply")
string_msg = '{"Ping_Reply": {}}'
m = mt.string_to_message_object(string_msg)
assert(str(m) == string_msg)

print("-- checking Gcode_Line")
string_msg = '{"Gcode_Line": {"line": "G0 X1.0 Y1.0"}}'
m = mt.string_to_message_object(string_msg)
assert(str(m) == string_msg)

print("-- checking Gcode_Line_Reply")
string_msg = '{"Gcode_Line_Reply": {"parse_status": 0}}'
m = mt.string_to_message_object(string_msg)
assert(str(m) == string_msg)

print("-- checking Gcode_Capacity")
string_msg = '{"Gcode_Capacity": {}}'
m = mt.string_to_message_object(string_msg)
assert(str(m) == string_msg)

print("-- checking Gcode_Capacity_Reply")
string_msg = '{"Gcode_Capacity_Reply": {"capacity": 1}}'
m = mt.string_to_message_object(string_msg)
assert(str(m) == string_msg)

print("-- checking Position")
string_msg = '{"Position": {}}'
m = mt.string_to_message_object(string_msg)
assert(str(m) == string_msg)

print("-- checking Position_Reply")
string_msg = '{"Position_Reply": {"x": 1.0, "y": 1.0, "z": 1.0}}'
m = mt.string_to_message_object(string_msg)
assert(str(m) == string_msg)

print("-- checking Endstop")
string_msg = '{"Endstop": {}}'
m = mt.string_to_message_object(string_msg)
assert(str(m) == string_msg)

print("-- checking Endstop_Reply")
string_msg = '{"Endstop_Reply": {"x": 1, "y": 1, "z": 0}}'
m = mt.string_to_message_object(string_msg)
assert(str(m) == string_msg)

print("-- checking parameter tokenisation")
string_msg = 'test'
m = mt.string_to_message_object(string_msg)
assert(mt.tokenise_parameters(string_msg) == [string_msg])
string_msg = 'test x'
m = mt.string_to_message_object(string_msg)
assert(mt.tokenise_parameters(string_msg) == ['test', 'x'])
string_msg = 'test x=1'
m = mt.string_to_message_object(string_msg)
assert(mt.tokenise_parameters(string_msg) == ['test', 'x=1'])
string_msg = 'test x="1 2 3"'
m = mt.string_to_message_object(string_msg)
assert(mt.tokenise_parameters(string_msg) == ['test', 'x="1 2 3"'])
string_msg = 'test x=1 2 3'
m = mt.string_to_message_object(string_msg)
assert(mt.tokenise_parameters(string_msg) == ['test', 'x=1', '2', '3'])

print("All tests passed!")