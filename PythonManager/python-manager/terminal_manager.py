import ctypes
import msvcrt
import re
import sys

class TerminalManager:
    def __init__(self, command_names: list, message_names: list,
                 command_name_to_params: dict, message_name_to_params: dict,
                 startup_message: str, logfile="./python-manager.out", prompt='>>'):
        self.exit = False
        self.tab_completion_mode = False
        # When special_char_mode toggles True, it indicates that the next character needs to be interpreted
        # differently. After 1 character, this mode goes False again.
        self.special_char_mode = False

        self.command_names = command_names
        self.message_names = message_names
        self.command_name_to_params = command_name_to_params
        self.message_name_to_params = message_name_to_params
        
        self.prompt = prompt
        self.user_input = f'{self.prompt}'
        self.logfile_loc = logfile
        self.logfile_handle = None

        # Session history tracking
        self.input_history = []
        self.input_history_idx = None

        # Tab completion
        self.tab_options = self.tab_completion_options()
        self.tab_choice_idx = None

        # Enable line wrapping
        sys.stdout.write('\x1b[H')
        sys.stdout.write('\x1b[0J')
        sys.stdout.write('\x1b[=7h')
        sys.stdout.write(f'{startup_message}\n')

         # Track where our cursor is at the start of a new user input
        self.input_start_cursor_row = self.current_cursor_pos()[1]
        sys.stdout.write(f'{self.prompt}')
        sys.stdout.flush()

        if len(self.logfile_loc) > 0:
            self.logfile_handle = open(self.logfile_loc, mode='w')

    """
    Clear the whole screen after the current cursor location.
    """
    def clear_after_cursor(self):
        sys.stdout.write('\x1b[0J')
        sys.stdout.flush()

    def clear_user_input(self):
        self.user_input = f'{self.prompt}'

    """ 
    Get our current cursor location
    """
    def current_cursor_pos(self):
        old_stdin_mode = ctypes.wintypes.DWORD()
        old_stdout_mode = ctypes.wintypes.DWORD()
        kernel32 = ctypes.windll.kernel32
        kernel32.GetConsoleMode(kernel32.GetStdHandle(-10), ctypes.byref(old_stdin_mode))
        kernel32.SetConsoleMode(kernel32.GetStdHandle(-10), 0)
        kernel32.GetConsoleMode(kernel32.GetStdHandle(-11), ctypes.byref(old_stdout_mode))
        kernel32.SetConsoleMode(kernel32.GetStdHandle(-11), 7)
        try:
            _ = ""
            sys.stdout.write("\x1b[6n")
            sys.stdout.flush()
            while not (_ := _ + sys.stdin.read(1)).endswith('R'):
                True
            res = re.match(r".*\[(?P<y>\d*);(?P<x>\d*)R", _)
        finally:
            kernel32.SetConsoleMode(kernel32.GetStdHandle(-10), old_stdin_mode)
            kernel32.SetConsoleMode(kernel32.GetStdHandle(-11), old_stdout_mode)
        if(res):
            return [int(res.group("x")), int(res.group("y"))]
        return [-1, -1]

    """
    Output a line of output to the screen and increment the cursor values.
    """
    def output_line(self, line: str, end='\n'):
        self.write_to_logfile(line)

        # clear the current line
        self.set_cursor_position(0, self.input_start_cursor_row)
        self.clear_after_cursor()

        # render output
        sys.stdout.write(line)
        sys.stdout.write(end)

        # re-render the user input line
        self.input_start_cursor_row = self.current_cursor_pos()[1]
        self.render()
        self.set_cursor_position(len(self.user_input)+1, self.input_start_cursor_row)
        sys.stdout.flush()

    """
    Read and display a given line rather than picking characters from the terminal.
    """
    def put_line(self, line: str) -> str:
        if len(line) == 0:
            self.user_input = self.prompt
            self.exit = True
            return None
        sys.stdout.write(f'{line}\n')
        sys.stdout.flush()
        self.input_start_cursor_row = self.current_cursor_pos()[1]
        self.write_to_logfile(self.prompt, end='')
        self.write_to_logfile(line)
        return line

    """
    Read the next character from the terminal and add it to the input buffer.
    Returns the current user input with the prompt stripped if a newline was pressed, otherwise None.
    """
    def read_line(self) -> str:
        c = msvcrt.getwch()

        if c == '\x03': # Ctrl + c
            self.exit = True
            self.set_cursor_position(0, self.input_start_cursor_row)
            self.clear_after_cursor()
        elif c == '\n' or c == '\r': # windows uses \r
            self.input_history.append(self.user_input)

            self.write_to_logfile(self.user_input)
            line = self.user_input[len(self.prompt):]
            self.user_input = f'{self.prompt}'

            sys.stdout.write(f'\n{self.prompt}')
            self.clear_after_cursor()
            sys.stdout.flush()

            self.input_start_cursor_row = self.current_cursor_pos()[1]

            # If we displayed a line from our session history, clear our related variables.
            if self.input_history_idx is not None:
                self.input_history_idx = None
            return line
        elif c == '\b': # Backspacke
            if len(self.user_input) > len(self.prompt):
                self.user_input = self.user_input[:-1]
        elif c == '\t':
            self.tab_options = self.tab_completion_options()

            if not self.tab_completion_mode:
                self.tab_completion_mode = True
            else:
                if len(self.tab_options) == 0:
                    return None
                
                if self.tab_choice_idx is None:
                    self.tab_choice_idx = 0

        elif c == '\x1B': # Escape character
            self.tab_completion_mode = False
        elif c == '\xe0' or c == '\000':
            self.special_char_mode = True
        elif ord(c) < 32 or ord(c) > 126: # outside printable character range
            pass
        else:
            if self.special_char_mode:
                # Left arrow
                if c == 'K':
                    pass
                # Up arrow
                elif c == 'H':
                    if self.input_history_idx is None: # Start scrolling through history
                        self.input_history_idx = -1
                    elif self.input_history_idx == -1 * len(self.input_history): # Maxed out
                        pass
                    else:
                        self.input_history_idx -= 1
                    self.user_input = self.input_history[self.input_history_idx]
                # Right arrow
                elif c == 'M':
                    pass
                # Down arrow
                elif c == 'P':
                    if self.input_history_idx is None:
                        pass
                    elif self.input_history_idx == -1: # Maxed out
                        pass
                    else:
                        self.input_history_idx += 1
                    self.user_input = self.input_history[self.input_history_idx]
            else:
                self.user_input += c

        return None

    def render(self):
        self.set_cursor_position(0, self.input_start_cursor_row)
        self.clear_after_cursor()

        sys.stdout.write(f'{self.user_input}')
        sys.stdout.flush()

        options = self.tab_options
        if options is None:
            return
        
        sys.stdout.write('\n')
        for line in options:
            sys.stdout.write(f'{line}\t')
        sys.stdout.flush()
        self.set_cursor_position(len(self.user_input)+1, self.input_start_cursor_row)

    def set_cursor_position(self, x, y):
        sys.stdout.write(f'\x1b[{y};{x}H')
        sys.stdout.flush()

    def set_exit(self):
        self.exit = True

    def set_input_start_cursor_row(self, y):
        self.input_start_cursor_row = y

    def tab_completion_options(self) -> list:
        if not self.tab_completion_mode or self.exit:
            return None

        # Check what commands we can match
        self.clear_after_cursor()
        input_to_search = self.user_input.split()[0]
        # TODO: need to sanitise input so it doesn't crash upon reading a regex special character
        pattern = re.compile(f'^{input_to_search[len(self.prompt):]}.*')
        tab_complete_options = []

        # Check against commands
        for k in self.command_names:
            is_match = re.match(pattern, k)
            if is_match is not None:
                tab_complete_options.append(k)

        # Check against messages
        for k in self.message_names:
            is_match = re.match(pattern, k)
            if is_match is not None:
                tab_complete_options.append(k)

        if len(tab_complete_options) == 0:
            tab_complete_options = ["[No known commands]"]
        elif len(tab_complete_options) < 3:
            # If there's less than 5 options then we can display the parameters required.
            action_to_params = {}
            tmp_options = []
            for opt in tab_complete_options:
                if opt not in self.message_name_to_params:
                    tmp_options.append(f'{opt}({self.command_name_to_params[opt]})')
                else:
                    tmp_options.append(f'{opt}({self.message_name_to_params[opt]})')
            tab_complete_options = tmp_options

        tab_complete_options = sorted(tab_complete_options)
        return sorted(tab_complete_options)

    def write_to_logfile(self, line: str, end='\n'):
        if self.logfile_handle is None:
            return

        self.logfile_handle.write(line)
        self.logfile_handle.write(end)
        self.logfile_handle.flush()

    """
    Used when entering a context.
    """
    def __enter__(self):
        return self

    """
    Used when exiting a context.
    """
    def __exit__(self, exc_type, exc_value, exc_tb):
        if self.logfile_handle is not None:
            if exc_value is not None:
                self.write_to_logfile(str(exc_value))
            self.logfile_handle.close()


# Local module testing
if __name__ == "__main__":
    b = Buffer()
    while not b.exit:
        b.read_line()
        b.render()