import os
import subprocess
import sys

BUILD_DIR = "build"
BIN_DIR = os.path.join(BUILD_DIR, "bin")
TEST_EXE = os.path.join(BIN_DIR, "FlightExplUseCase_tst.exe")

def run(cmd, cwd=None):
    print(f"\n>>> {' '.join(cmd)}")
    result = subprocess.run(cmd, cwd=cwd, shell=True)
    if result.returncode != 0:
        print(f"Command failed: {' '.join(cmd)}")
        sys.exit(result.returncode)

if not os.path.exists(BUILD_DIR):
    os.makedirs(BUILD_DIR)   

# Step 1: CMake configure
if not os.path.exists(os.path.join(BUILD_DIR, "CMakeCache.txt")):
    run(["cmake", ".."], cwd=BUILD_DIR)

# Step 2: Build
run(["cmake", "-S", ".", "-B", BUILD_DIR])
run(["cmake", "--build", "."], cwd=BUILD_DIR)

# Step 3: Run test executable directly
if os.path.exists(TEST_EXE):
    run([os.path.abspath(TEST_EXE)])
else:
    print(f"Test executable not found: {TEST_EXE}")

# Step 4: Run CTest
run(["ctest", "--output-on-failure"], cwd=BUILD_DIR)