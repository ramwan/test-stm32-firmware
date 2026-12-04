A port of GRBL for STM32 microcontrollers intended for controlling an XYZ gantry system akin
to a 3D printer. Main files are found under "Libraries" and "Core/Src/main.c". A python script
inside "PythonManager" communicates with the microcontroller via a custom protocol over UART
which buffers Gcode lines and sends it to the controller for execution.
