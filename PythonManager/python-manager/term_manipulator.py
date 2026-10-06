import ctypes
from ctypes import wintypes
import msvcrt
import os
import re
import sys

class Buffer:
    def __init__(self):
        self.buffer = []
        self.exit = False
        self.prompt = '>>'
        self.user_input = f'{self.prompt}'
        self.info_buffer = []
        self.command_cursor_pos = self.cursorPos()

        # Enable line wrapping
        sys.stdout.write('\x1b[=7h')
        sys.stdout.flush()

    def cursorPos(self):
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

    def read_char(self):
        # Track where our cursor is at the start of a new user input
        if self.command_cursor_pos is None:
            self.command_cursor_pos = self.cursorPos()

        c = msvcrt.getwch()
        s = os.get_terminal_size()
        line_clear_cond = 1
        
        if c == '\x03': # Ctrl + c
            self.exit = True
            return
        elif c == '\n' or c == '\r': # windows uses \r
            self.command_cursor_pos = None
            self.info_buffer = []
            self.buffer += self.user_input
            self.user_input = f'{self.prompt}'

            sys.stdout.write('\n')
            sys.stdout.flush()
            return
        elif c == '\b':
            line_clear_cond = -1
            if len(self.user_input) > 0:
                self.user_input = self.user_input[:-1]
        elif c == '\t':
            # Don't repeat print suggested commands
            if len(self.info_buffer) > 0:
                return
            
            self.info_buffer = ["[No known commands]"]
            sys.stdout.write('\n')
            for line in self.info_buffer:
                sys.stdout.write(line)
            sys.stdout.flush()
            return
        else:
            self.user_input += c

        sys.stdout.write(f'\x1b[{self.command_cursor_pos[1]};{self.command_cursor_pos[0]}H')
        sys.stdout.write('\x1b[0J')

        sys.stdout.write(f'{self.user_input}')
        sys.stdout.flush()

    def render(self):
        pass

b = Buffer()
sys.stdout.write(f'{b.prompt}')
sys.stdout.flush()
while not b.exit:
    b.read_char()