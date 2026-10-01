import os
import os.path as path
import shutil

prefix = 'C:\\Users\\rayw4\\Documents\\test-stm32-firmware\\Libraries'
dest = 'C:\\msys64\\home\\rayw4\\test-stm32-firmware-tests'

files = [
	'gcode.h', 'gcode.c',
	'settings.h',
	'utils.h'
]


# Regenerate the test directory.
shutil.rmtree(dest, ignore_errors=True)
os.mkdir(dest)

# Create the test dir main c file.
main_file = '// This file is auto-generated. Any changes will be overwritten.\n#include <stdio.h>\n\n'
for f in files:
	if f[-2:] == '.c':
		continue
		
	main_file += f'#include "{f}"'
	main_file += '\n'
main_file += """
int main()
{
	printf("Running unit tests...");
	return 0;
}
"""
with open(path.join(dest, 'main.c'), mode='w') as f:
	f.write(main_file)
	
# Create the test dir makefile.
makefile = "# This file is auto-generated. Any changes will be overwritte.\n\ntarget:\n\tgcc main.c "
for f in files:
	if f[-2:] == '.c':
		continue
	makefile += f
	makefile += ' '
makefile += '-I /usr/include/unity'
with open(path.join(dest, 'makefile'), mode='w') as f:
		f.write(makefile)

for f in files:
	shutil.copy(path.join(prefix, f), path.join(dest, f))