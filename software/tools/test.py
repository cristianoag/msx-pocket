"""Run portable tests without the ESP32 SDK."""

import os
from pathlib import Path
import shutil
import subprocess
import sys

root = Path(__file__).resolve().parent.parent
output = root / ".pio" / "host-tests.exe"
output.parent.mkdir(parents=True, exist_ok=True)
compiler = os.environ.get("CXX") or shutil.which("clang++") or shutil.which("g++")
if not compiler:
    sys.exit("CXX compiler not found; install Clang or GCC")
subprocess.run([compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-static",
                "-I" + str(root / "src"), str(root / "tests" / "test.cpp"),
                "-o", str(output)], check=True, cwd=root)
subprocess.run([str(output)], check=True)
