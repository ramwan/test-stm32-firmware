import struct
import tokenise

# not including 1 byte at the start indicating size
MESSAGE_MAX_SIZE = 127

"""
Message structure:
- byte [0] -> message type
"""
header_size = 1
message_name_to_value = {
    # "Error": -1,
    # "Unknown": 0,
    "Ping": 1,
    "Ping_Reply": 2,
    "Gcode_Line": 3,
    "Gcode_Line_Reply": 4,
    "Gcode_Capacity": 5,
    "Gcode_Capacity_Reply": 6,
    "Position": 7,
    "Position_Reply": 8,
    "Endstop_Status": 9,
    "Endstop_Status_Reply": 10,
    "Reset": 11,
    "Statistics": 12,
    "Statistics_Reply": 13
}
# message_name_to_params defined at end of file
message_value_to_name = {}
for k, v in message_name_to_value.items():
    message_value_to_name[v] = k

class Base_Message:
    def __init__(self):
        pass

    def as_message(self) -> bytes:
        return None

    def expected_reply_type(self) -> str:
        return None

    def expected_reply_size(self) -> int:
        return 0

    def __str__(self) -> str:
        return None

    @staticmethod
    def message_size(self) -> int:
        return 0
    
    @staticmethod
    def params_list() -> str:
        return "N/A"

class Error_Message:
    def __init__(self, *args, **kwargs):
        self.err_str = kwargs['error']

    def __str__(self) -> str:
        return f'Error: {self.err_str}'

class Unknown_Message:
    def __init__(self, *args, **kwargs):
        self.err_str = kwargs['line']

    def __str__(self) -> str:
        return f'Unknown line: {self.err_str}'

class Ping(Base_Message):
    def __init__(self, *args, **kwargs):
        if len(kwargs) > 0:
            raise RuntimeError("too many arguments")

    def as_message(self) -> bytes:
        return bytes([header_size] + [message_name_to_value["Ping"]])

    def expected_reply_type(self) -> str:
        return "Ping_Reply"

    def expected_reply_size(self) -> int:
        return Ping_Reply.message_size()

    def __str__(self) -> str:
        return 'Ping'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size():
        return header_size

class Ping_Reply(Base_Message):
    def __init__(self, *args, **kwargs):
        if len(kwargs) > 0:
            raise RuntimeError("too many arguments")

    def as_message(self) -> bytes:
        return bytes([header_size] + [message_name_to_value["Ping_Reply"]])

    def __str__(self) -> str:
        return 'Ping_Reply'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size():
        return header_size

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

    def as_message(self) -> bytes:
            m = [header_size + len(self.line)] + [message_name_to_value["Gcode_Line"]]
            for c in self.line:
                m.append(ord(c))
            return bytes(m)

    def expected_reply_type(self) -> str:
        return "Gcode_Line_Reply"

    def expected_reply_size(self) -> int:
            return Gcode_Line_Reply.message_size()

    def __str__(self) -> str:
        return f'Gcode_Line line="{self.line}"'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size() -> int:
        return MESSAGE_MAX_SIZE

    @staticmethod
    def params_list() -> str:
        return "line(:string)"

class Gcode_Line_Reply(Base_Message):
    """
    Message structure:
    - header
    - byte [1] -> 0 or 1 indicating success/error
    """
    def __init__(self, *args, **kwargs):
        if 'parse_status' not in kwargs:
            raise RuntimeError('missing argument: "parse_status"')
        
        self.parse_status = int(kwargs['parse_status'])

    def as_message(self) -> bytes:
        return bytes([header_size + 1] + [message_name_to_value["Gcode_Line_Reply"]] + [self.parse_status])

    def __str__(self) -> str:
        return f'Gcode_Line_Reply parse_status={self.parse_status}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size() -> int:
        return header_size + 1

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
            return Gcode_Capacity_Reply.message_size()

    def __str__(self) -> str:
        return 'Gcode_Capacity'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size() -> int:
        return header_size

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
        self.capacity = int(kwargs['capacity'])

    def as_message(self) -> bytes:
        return bytes([header_size + 1] + [message_name_to_value["Gcode_Capacity_Reply"]] + [self.capacity])

    def __str__(self) -> str:
        return f'Gcode_Capacity_Reply capacity={self.capacity}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size() -> int:
        return header_size + 1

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
            return Position_Reply.message_size()

    def __str__(self) -> str:
        return 'Position'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size() -> int:
        return header_size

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
        if 'r' not in kwargs:
            raise RuntimeError('missing argument: "r"')

        self.x = float(kwargs['x'])
        self.y = float(kwargs['y'])
        self.z = float(kwargs['z'])
        self.r = float(kwargs['r'])

    def as_message(self) -> bytes:
        return bytes([header_size] + [message_name_to_value["Position_Reply"]])

    def expected_reply_type(self) -> str:
        return "Position_Reply"

    def __str__(self) -> str:
        return f'Position_Reply x={self.x} y={self.y} z={self.z} r={self.r}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size() -> int:
        return header_size + 16

    @staticmethod
    def params_list() -> str:
        return "x(:float) y(:float) z(:float) r(:float)"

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
            return Endstop_Status_Reply.message_size()

    def __str__(self) -> str:
        return 'Endstop_Status'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size() -> int:
        return header_size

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

        self.x = bool(kwargs['x'])
        self.y = bool(kwargs['y'])
        self.z = bool(kwargs['z'])

    def as_message(self) -> bytes:
        b = 0
        if self.x:
            b |= 1<<8
        if self.y:
            b |= 1<<7
        if self.z:
            b |= 1<<6
        return bytes([header_size] + [message_name_to_value["Endstop_Status_Reply"]] + [b])

    def __str__(self) -> str:
        return f'Endstop_Status_Reply x={self.x} y={self.y} z={self.z}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size() -> int:
        return header_size + 1    

    @staticmethod
    def params_list() -> str:
        return 'x(:bool) y(:bool) z(:bool)'

class Reset(Base_Message):
    """
    """
    def __init__(self, *args, **kwargs):
        if len(kwargs) > 0:
            raise RuntimeError("too many arguments")

    def as_message(self) -> bytes:
        return bytes([header_size, message_name_to_value["Reset"]])

    def expected_reply_size(self) -> int:
        return -1

    def __str__(self) -> str:
        return "Reset"

    def __repr__(self) -> str:
        return self.__str_()

    @staticmethod
    def message_size() -> int:
        return header_size

class Statistics(Base_Message):
    """
    """
    def __init__(self, *args, **kwargs):
        if len(kwargs) > 0:
            raise RuntimeError("too many arguments")

    def as_message(self) -> bytes:
        return bytes([header_size] + [message_name_to_value["Statistics"]])

    def expected_reply_type(self) -> str:
        return "Statistics_Reply"

    def expected_reply_size(self) -> int:
            return Statistics_Reply.message_size()

    def __str__(self) -> str:
        return "Statistics"

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size() -> int:
        return header_size

class Statistics_Reply(Base_Message):
    """
    """
    def __init__(self, *args, **kwargs):
        if 'gcode_parser_average_cycles' not in kwargs:
            raise RuntimeError('missing argument: "gcode_parser_average_cycles"')
        if 'gcode_parser_max_cycles' not in kwargs:
            raise RuntimeError('missing argument: "gcode_parser_max_cycles"')
        if 'gcode_call_count' not in kwargs:
            raise RuntimeError('missing argument: "gcode_call_count"')

        self.gcode_parser_average_cycles = float(kwargs['gcode_parser_average_cycles'])
        self.gcode_parser_max_cycles = int(kwargs['gcode_parser_max_cycles'])
        self.gcode_call_count = int(kwargs['gcode_call_count'])

    def as_message(self) -> bytes:
        return bytes([Statistics_Reply.message_size(), message_name_to_value["Statistics_Reply"],
                      self.gcode_parser_average_time, self.gcode_parser_max_time])

    def __str__(self) -> str:
        return f'Statistics_Reply gcode_parser_average_cycles={self.gcode_parser_average_cycles} ' +\
                                f'gcode_parser_max_cycles={self.gcode_parser_max_cycles} ' +\
                                f'gcode_call_count={self.gcode_call_count}'

    def __repr__(self) -> str:
        return self.__str__()

    @staticmethod
    def message_size() -> int:
        return header_size + 4 * 3 # header_size + sizeof(_float_ or _uint32_) * num fields

    @staticmethod
    def params_list() -> str:
        return 'gcode_parser_average_cycles(:float) gcode_parser_max_cycles(:uint32)'
    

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
    "Endstop_Status_Reply": Endstop_Status_Reply.params_list(),
    "Reset": Reset.params_list(),
    "Statistics": Statistics.params_list(),
    "Statistics_Reply": Statistics_Reply.params_list()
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
        x = struct.unpack('f', msg[2:6])[0]
        y = struct.unpack('f', msg[6:10])[0]
        z = struct.unpack('f', msg[10:14])[0]
        r = struct.unpack('f', msg[14:18])[0]
        return Position_Reply(x=x, y=y, z=z, r=r)
    elif t == "Endstop_Status":
        return Endstop_Status()
    elif t == "Endstop_Status_Reply":
        return Endstop_Status_Reply(x=msg[2]&(1<<8), y=msg[2]&(1<<7), z=msg[2]&(1<<6))
    elif t == "Reset":
        return Reset()
    elif t == "Statistics":
        return Statistics()
    elif t == "Statistics_Reply":
        gpat = struct.unpack('f', msg[2:6])[0]
        gpmt = struct.unpack('I', msg[6:10])[0]
        gcc  = struct.unpack('I', msg[10:14])[0]
        return Statistics_Reply(gcode_parser_average_cycles=gpat,
                                gcode_parser_max_cycles=gpmt,
                                gcode_call_count=gcc)

    return None

def string_to_message_object(s: str):    
    parts = tokenise.tokenise_parameters(s)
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
        elif parts[0] == "Endstop_Status":
            return Endstop_Status(**params)
        elif parts[0] == "Endstop_Status_Reply":
            return Endstop_Status_Reply(**params)
        elif parts[0] == "Reset":
            return Reset()
        elif parts[0] == "Statistics":
            return Statistics(**params)
        elif parts[0] == "Statistics_Reply":
            return Statistics_Reply(**params)
    except RuntimeError as e:
        return Error_Message(error=str(e))

    return Unknown_Message(line=s)