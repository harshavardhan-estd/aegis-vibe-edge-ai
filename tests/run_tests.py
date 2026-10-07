#!/usr/bin/env python3
"""
AegisVibe Automated Test Orchestrator & Benchmark Suite
Runs native unit tests and verifies DSP mathematics and inference.
"""

import os
import sys
import subprocess
import shutil

ROOT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
TESTS_DIR = os.path.join(ROOT_DIR, "tests")
BUILD_DIR = os.path.join(ROOT_DIR, "build_test")

TEST_TARGETS = [
    {
        "name": "Fast Fourier Transform (FFT & Windowing)",
        "srcs": ["tests/test_fft.c", "src/dsp/aegis_fft.c"],
        "bin": "test_fft"
    },
    {
        "name": "Time-Domain Feature Extraction (RMS & Kurtosis)",
        "srcs": ["tests/test_features.c", "src/dsp/aegis_features.c", "src/dsp/aegis_fft.c"],
        "bin": "test_features"
    },
    {
        "name": "ISO 10816-3 & TinyML Anomaly Classifier",
        "srcs": ["tests/test_anomaly.c", "src/tinyml/iso_10816.c", "src/tinyml/anomaly_detector.c"],
        "bin": "test_anomaly"
    }
]

def main():
    print("=" * 65)
    print("  AegisVibe Automated Embedded Test Suite")
    print("=" * 65)

    os.makedirs(BUILD_DIR, exist_ok=True)
    all_passed = True

    # Check compiler
    compiler = shutil.which("gcc") or shutil.which("clang")
    if not compiler:
        print("[ERROR] Neither GCC nor Clang compiler found on PATH.")
        sys.exit(1)

    print(f"[TOOLCHAIN] Using compiler: {compiler}\n")

    for target in TEST_TARGETS:
        print(f"--> Building & Running: {target['name']}")
        exe_path = os.path.join(BUILD_DIR, target['bin'] + (".exe" if os.name == "nt" else ""))
        full_srcs = [os.path.join(ROOT_DIR, s) for s in target['srcs']]

        cmd = [
            compiler,
            "-I" + os.path.join(ROOT_DIR, "include"),
            "-I" + os.path.join(ROOT_DIR, "tests"),
            "-Wall", "-Wextra",
            "-o", exe_path
        ] + full_srcs + ["-lm"]

        compile_res = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        if compile_res.returncode != 0:
            print(f"    [COMPILE FAIL] {target['name']}")
            print(compile_res.stderr)
            all_passed = False
            continue

        run_res = subprocess.run([exe_path], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        if run_res.returncode == 0:
            print(f"    [PASS] {target['name']}")
            for line in run_res.stdout.strip().splitlines():
                if line.startswith("PASS:"):
                    print(f"      {line}")
        else:
            print(f"    [EXEC FAIL] {target['name']}")
            print(run_res.stdout)
            print(run_res.stderr)
            all_passed = False

    # Cleanup test build dir
    shutil.rmtree(BUILD_DIR, ignore_errors=True)

    print("-" * 65)
    if all_passed:
        print("ALL EMBEDDED TEST SUITES PASSED SUCCESSFULLY.")
        sys.exit(0)
    else:
        print("ONE OR MORE TEST SUITES FAILED.")
        sys.exit(1)

if __name__ == "__main__":
    main()
