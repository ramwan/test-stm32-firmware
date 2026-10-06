import json
import struct

"""
Message structure:
- byte [0] -> message type
"""
header_size = 1
message_name_to_value = {
    "Unknown": 0,
    "Ping": 1,
    "Ping_Reply": 2,
    "Gcode_Line": 3,
    "Gcode_Line_Reply": 4,
    "Gcode_Capacity": 5,
    "Gcode_Capacity_Reply": 6,
    "Position": 7,
    "Position_Reply": 8,
    "Endstop_Status": 9,
    "Endstop_Status_Reply": 10
}
# message_name_to_params defined at end of file
message_value_to_name = {}
for k, v in message_name_to_value.items():
    message_value_to_name[v] = k

class Base_Message:
    def __init__(self):
        pass

    def expected_reply_type(self) -> str:
        return None

    def expected_reply_size(self) -> int:
        return 0

    def as_message(self) -> bytes:
        return None

    def __str__(self) -> str:
        return None
    
    @staticmethod
    def params_list() -> str:
        return "N/A"

class Ping(Base_Message):
    def __init__(self, *args, **kwargs):
        if len(kwargs) > 0:
            raise RuntimeError("too many arguments")

    def expected_reply_type(self) -> str:
        return "Ping_Reply"

    def expected_reply_size(self) -> int:
        return header_size

    def as_message(self) -> bytes:
        return bytes([header_size] + [message_name_to_value["Ping"]])

    def __str__(self) -> str:
        return '{"Ping": {}}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def from_json(json_dict):
        if len(json_dict.keys()) > 0:
            raise RuntimeError(f"too many keys for Ping: {json_dict}")
        return Ping()

class Ping_Reply(Base_Message):
    def __init__(self, *args, **kwargs):
        if len(kwargs) > 0:
            raise RuntimeError("too many arguments")

    def as_message(self) -> bytes:
        return bytes([header_size] + [message_name_to_value["Ping_Reply"]])

    def __str__(self) -> str:
        return '{"Ping_Reply": {}}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def from_json(json_dict):
        if len(json_dict.keys()) > 0:
            raise RuntimeError(f"too many keys for Ping_Reply: {json_dict}")
        return Ping_Reply()

class Gcode_Line(Base_Message):
    """
    Message structure:
    - header
    - bytes [1:]  -> string Gcode line
    """
    def __init__(self, *args, **kwargs):
        if 'line' not in kwargs:
            raise RuntimeError('missing argument: "line"')
        if len(kwargs['line']) > 256:
            raise RuntimeError('gcode line too long (> 256)')

        self.type = message_name_to_value["Gcode_Line"]
        self.line = kwargs["line"]

    def expected_reply_type(self) -> str:
        return "Gcode_Line_Reply"

    def expected_reply_size(self) -> int:
            return header_size + 1

    def as_message(self) -> bytes:
        m = [header_size + len(self.line)] + [message_name_to_value["Gcode_Line"]]
        for c in self.line:
            m.append(ord(c))
        return bytes(m)

    def __str__(self) -> str:
        return f'{{"Gcode_Line": {{"line": "{self.line}"}}}}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def from_json(json_dict):
        if len(json_dict.keys()) != 1:
            raise RuntimeError(f"wrong number of keys for Gcode_Line, requires 'line': {json_dict}")
        if 'line' not in json_dict:
            raise RuntimeError(f"incorrect key name, expected 'line': {json_dict}")
        return Gcode_Line(line=json_dict['line'])

    @staticmethod
    def params_list() -> str:
        return "gcode_line(:string)"

class Gcode_Line_Reply(Base_Message):
    """
    Message structure:
    - header
    - byte [1] -> 0 or 1 indicating success/error
    """
    def __init__(self, *args, **kwargs):
        if 'parse_status' not in kwargs:
            raise RuntimeError('missing argument: "parse_status"')
        
        self.parse_status = kwargs['parse_status']

    def as_message(self) -> bytes:
        return bytes([header_size + 1] + [message_name_to_value["Gcode_Line_Reply"]] + [self.parse_status])

    def __str__(self) -> str:
        return f'{{"Gcode_Line_Reply": {{"parse_status": {self.parse_status}}}}}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def from_json(json_dict):
        if len(json_dict.keys()) != 1:
            raise RuntimeError(f"wrong number of keys for Gcode_Line_Reply: requires 'parse_status': {json_dict}")
        if 'parse_status' not in json_dict:
            raise RuntimeError(f"incorrect key name, expected 'parse_status': {json_dict}")
        return Gcode_Line_Reply(parse_status=json_dict['parse_status'])

    @staticmethod
    def params_list() -> str:
        return "parse_status(:bool)"

class Gcode_Capacity(Base_Message):
    """
    This message also can serve as a heartbeat message.
    """
    def __init__(self, *args, **kwargs):
        if len(kwargs) > 0:
            raise RuntimeError("too many arguments")

    def as_message(self) -> bytes:
        return bytes([header_size] + [message_name_to_value["Gcode_Capacity"]])

    def expected_reply_type(self) -> str:
        return "Gcode_Capacity_Reply"

    def expected_reply_size(self) -> int:
            return header_size + 1

    def __str__(self) -> str:
        return '{"Gcode_Capacity": {}}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def from_json(json_dict):
        if len(json_dict.keys()) > 0:
            raise RuntimeError(f"wrong number of keys for Gcode_Capacity, should be 0: {json_dict}")
        return Gcode_Capacity()

    @staticmethod
    def params_list() -> str:
        return "N/A"

class Gcode_Capacity_Reply(Base_Message):
    """
    Message structure:
    - header
    - byte[1] -> gcode buffer capacity remaining
    """
    def __init__(self, *args, **kwargs):
        if 'capacity' not in kwargs:
            raise RuntimeError('missing argument: "capacity"')

        self.capacity = kwargs['capacity']

    def as_message(self) -> bytes:
        return bytes([header_size + 1] + [message_name_to_value["Gcode_Capacity_Reply"]] + [self.capacity])

    def __str__(self) -> str:
        return f'{{"Gcode_Capacity_Reply": {{"capacity": {self.capacity}}}}}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def from_json(json_dict):
        if len(json_dict.keys()) != 1:
            raise RuntimeError(f"wrong number of keys for Gcode_Capacity_Reply, expected 'capacity': {json_dict}")
        if 'capacity' not in json_dict:
            raise RuntimeError(f"incorrect key name, expected 'capacity': {json_dict}")
        return Gcode_Capacity_Reply(capacity=json_dict['capacity'])

    @staticmethod
    def params_list() -> str:
        return "capacity(:int8_t)"

class Position(Base_Message):
    """
    """
    def __init__(self, *args, **kwargs):
        if len(kwargs) > 0:
            raise RuntimeError("too many arguments")

    def as_message(self) -> bytes:
        return bytes([header_size] + [message_name_to_value["Position"]])

    def expected_reply_type(self) -> str:
        return "Position_Reply"

    def expected_reply_size(self) -> int:
            return header_size + 12

    def __str__(self) -> str:
        return '{"Position": {}}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def from_json(json_dict):
        if len(json_dict.keys()) > 0:
            raise RuntimeError(f"wrong number of keys for Position, should be 0: {json_dict}")
        return Position()

class Position_Reply(Base_Message):
    """
    """
    def __init__(self, *args, **kwargs):
        if 'x' not in kwargs:
            raise RuntimeError('missing argument: "x"')
        if 'y' not in kwargs:
            raise RuntimeError('missing argument: "y"')
        if 'z' not in kwargs:
            raise RuntimeError('missing argument: "z"')

        self.x = struct.unpack('f', kwargs['x'])[0]
        self.y = struct.unpack('f', kwargs['y'])[0]
        self.z = struct.unpack('f', kwargs['z'])[0]

    def as_message(self) -> bytes:
        return bytes([header_size] + [message_name_to_value["Position_Reply"]])

    def expected_reply_type(self) -> str:
        return "Position_Reply"

    def __str__(self) -> str:
        return f'{{"Position_Reply": {{"x": {self.x}, "y": {self.y}, "z": {self.z}}}}}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def from_json(json_dict):
        if len(json_dict.keys()) != 3:
            raise RuntimeError(f"wrong number of keys for Position_Reply, should be 'x', 'y', 'z': {json_dict}")
        if 'x' not in json_dict or 'y' not in json_dict or 'z' not in json_dict:
            raise RuntimeError(f"missing fields in Position_Reply, expecting 'x', 'y', 'z': {json_dict}")
        return Position_Reply(x=struct.pack('f', float(json_dict['x'])),
                              y=struct.pack('f', float(json_dict['y'])),
                              z=struct.pack('f', float(json_dict['z'])))

    @staticmethod
    def params_list() -> str:
        return "x(:float) y(:float) z(:float)"

class Endstop_Status(Base_Message):
    """
    """
    def __init__(self, *args, **kwargs):
        if len(kwargs) > 0:
            raise RuntimeError("too many arguments")

    def as_message(self) -> bytes:
        return bytes([header_size] + [message_name_to_value["Endstop_Status"]])

    def expected_reply_type(self) -> str:
        return "Endstop_Status_Reply"

    def expected_reply_size(self) -> int:
            return header_size + 1

    def __str__(self) -> str:
        return '{"Endstop_Status": {}}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def from_json(json_dict):
        if len(json_dict.keys()) > 0:
            raise RuntimeError(f"wrong number of keys for Endstop, should be 0: {json_dict}")
        return Endstop_Status()

class Endstop_Status_Reply(Base_Message):
    """
    """
    def __init__(self, *args, **kwargs):
        if 'x' not in kwargs:
            raise RuntimeError('missing argument: "x"')
        if 'y' not in kwargs:
            raise RuntimeError('missing argument: "y"')
        if 'z' not in kwargs:
            raise RuntimeError('missing argument: "z"')

        self.x = kwargs['x']
        self.y = kwargs['y']
        self.z = kwargs['z']

    def as_message(self) -> bytes:
        b = 0
        if self.x:
            b |= 1<<8
        if self.y:
            b |= 1<<7
        if self.z:
            b |= 1<<6
        return bytes([header_size] + [message_name_to_value["Endstop_Status_Reply"]] + [b])

    def expected_reply_type(self) -> str:
        return "Endstop_Status_Reply"

    def __str__(self) -> str:
        return f'{{"Endstop_Status_Reply": {{"x": {self.x}, "y": {self.y}, "z": {self.z}}}}}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def from_json(json_dict):
        if len(json_dict.keys()) != 3:
            raise RuntimeError(f"wrong number of keys for Endstop_Reply, should be 'x', 'y', 'z': {json_dict}")
        if 'x' not in json_dict or 'y' not in json_dict or 'z' not in json_dict:
            raise RuntimeError(f"missing fields in Endstop_Reply, expecting 'x', 'y', 'z': {json_dict}")
        return Endstop_Status_Reply(x=int(json_dict['x']),
                                    y=int(json_dict['y']),
                                    z=int(json_dict['z']))

    @staticmethod
    def params_list() -> str:
        return "x(:bool) y(:bool) z(:bool)"

######################################################################################

message_name_to_params = {
    "Unknown": "[N/A]",
    "Ping": Ping.params_list(),
    "Ping_Reply": Ping_Reply.params_list(),
    "Gcode_Line": Gcode_Line.params_list(),
    "Gcode_Line_Reply": Gcode_Line_Reply.params_list(),
    "Gcode_Capacity": Gcode_Capacity.params_list(),
    "Gcode_Capacity_Reply": Gcode_Capacity_Reply.params_list(),
    "Position": Position.params_list(),
    "Position_Reply": Position_Reply.params_list(),
    "Endstop_Status": Endstop_Status.params_list(),
    "Endstop_Status_Reply": Endstop_Status_Reply.params_list()
}

######################################################################################

def parse_message_type(b: int) -> str:
    if b not in message_value_to_name:
        return None
    return message_value_to_name[b]

def message_bytes_to_object(msg: bytes):
    if len(msg) < 2:
        return None

    t = parse_message_type(msg[1])
    if t is None:
        return None
    elif t == "Ping":
        return Ping()
    elif t == "Ping_Reply":
        return Ping_Reply()
    elif t == "Gcode_Line":
        return Gcode_Line(line=msg[2:])
    elif t == "Gcode_Line_Reply":
        return Gcode_Line_Reply(parse_status=msg[2])
    elif t == "Gcode_Capacity":
        return Gcode_Capacity()
    elif t == "Gcode_Capacity_Reply":
        return Gcode_Capacity_Reply(capacity=msg[2])
    elif t == "Position":
        return Position()
    elif t == "Position_Reply":
        return Position_Reply(x=msg[2:6], y=msg[6:10], z=msg[10:14])
    elif t == "Endstop":
        return Endstop_Status()
    elif t == "Endstop_Reply":
        return Endstop_Status_Reply(x=msg[2]&(1<<8), y=msg[2]&(1<<7), z=msg[2]&(1<<6))

def tokenise_parameters(s: str) -> list:
    l = []
    curr = ''
    double_quote = False
    single_quote = False
    for c in s:
        if c == ' ':
            if double_quote or single_quote:
                curr += c
            else:
                l.append(curr)
                curr = ''
        elif c == '"':
            double_quote ^= True
        elif c == "'":
            single_quote ^= True
        else:
            curr += c
    if curr != '':
        l.append(curr)
    return l

def string_to_message_object(s: str):    
    parts = tokenise_parameters(s)
    params = dict()
    if len(parts) > 1:
        for part in parts[1:]:
            elems = part.split('=', maxsplit=1)
            if len(elems) <= 1:
                raise RuntimeError(f'parameter missing value ({part})')
            params[elems[0]] = elems[1]

    try:
        if parts[0] == "Ping":
            return Ping(**params)
        elif parts[0] == "Ping_Reply":
            return Ping_Reply(**params)
        elif parts[0] == "Gcode_Line":
            return Gcode_Line(**params)
        elif parts[0] == "Gcode_Line_Reply":
            return Gcode_Line_Reply(**params)
        elif parts[0] == "Gcode_Capacity":
            return Gcode_Capacity(**params)
        elif parts[0] == "Gcode_Capacity_Reply":
            return Gcode_Capacity_Reply(**params)
        elif parts[0] == "Position":
            return Position(**params)
        elif parts[0] == "Position_Reply":
            return Position_Reply(**params)
        elif parts[0] == "Endstop":
            return Endstop_Status(**params)
        elif parts[0] == "Endstop_Reply":
            return Endstop_Status_Reply(**params)
    except RuntimeError as e:
        print(e)

    return None