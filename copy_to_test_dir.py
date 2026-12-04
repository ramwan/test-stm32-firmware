import os
import os.path as path
import shutil

lib_prefix = 'C:\\Users\\rayw4\\Documents\\test-stm32-firmware\\Libraries'
test_prefix = 'C:\\Users\\rayw4\\Documents\\test-stm32-firmware\\UnitTests'
dest = 'C:\\msys64\\home\\rayw4\\test-stm32-firmware-tests'

lib_files = [
	'gcode.h', 'gcode.c',
	'planner.h', 'planner.c',
	'ring_buffers.h', 'ring_buffers.c',
	'default.h',
	'settings.h',
	'utils.h', 'utils.c'
]
test_files = [
	'test_gcode.h',
	'test_planner.h',
	'test_ring_buffers.h'
]

# Regenerate the test directory.
shutil.rmtree(dest, ignore_errors=True)
os.mkdir(dest)

# Create the test dir main c file.
main_file = '// This file is auto-generated. Any changes will be overwritten.\n\n#include <stdio.h>\n#include <unity.h>\n\n'
for f in test_files:
	if f[-2:] == '.c':
		continue
		
	main_file += f'#include "{f}"'
	main_file += '\n'
main_file += """
void setUp() {}
void tearDown() {}

int main()
{
	printf("Running unit tests...\\n");
	UNITY_BEGIN();
	RUN_TEST(test_gcode_parse);
	RUN_TEST(test_gcode_state);
	RUN_TEST(test_plan_buffer);
	RUN_TEST(test_ring_buffers);
	UNITY_END();
	return 0;
}
"""
with open(path.join(dest, 'main.c'), mode='w') as f:
	f.write(main_file)
	
# Create the test dir makefile.
makefile = "# This file is auto-generated. Any changes will be overwritte.\n\ntarget:\n\tgcc main.c "
for f in lib_files:
	if f[-2:] == '.h':
		continue
	makefile += f
	makefile += ' '
makefile += '-D_TEST_=1 -I/usr/include/unity -L/usr/lib -lunity'
with open(path.join(dest, 'makefile'), mode='w') as f:
		f.write(makefile)

for f in lib_files:
	shutil.copy(path.join(lib_prefix, f), path.join(dest, f))
for f in test_files:
	shutil.copy(path.join(test_prefix, f), path.join(dest, f))