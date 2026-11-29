import argparse
import json
import os
import subprocess
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", default="g++")
    parser.add_argument("--zig", action="store_true")
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent

    with tempfile.TemporaryDirectory(prefix="ups-tests-") as directory:
        executable = Path(directory) / ("test_ups.exe" if os.name == "nt" else "test_ups")
        command = [args.compiler]
        if args.zig:
            command.append("c++")
        command += [
            "-std=c++11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-I", str(root / "tests" / "stubs"),
            "-I", str(root / "PowercomDashboard"),
            str(root / "tests" / "test_ups.cpp"),
            str(root / "PowercomDashboard" / "UpsProtocol.cpp"),
            str(root / "PowercomDashboard" / "UpsPoller.cpp"),
            str(root / "PowercomDashboard" / "UpsJson.cpp"),
            str(root / "PowercomDashboard" / "WebInterface.cpp"),
            "-o", str(executable),
        ]
        subprocess.run(command, check=True)
        output = subprocess.run([str(executable)], check=True, capture_output=True, text=True)
        initial, valid, stale = [json.loads(line) for line in output.stdout.splitlines()]

        assert initial == {"status": "not_polled", "polling": False, "data": None}
        assert valid["status"] == "ok" and valid["polling"] is False
        assert valid["data"]["age_ms"] == 50 and valid["data"]["on_battery"] is True
        assert valid["data"]["raw"] == {
            "load": 42, "battery": 198, "input_voltage": 135, "output_voltage": 135,
            "input_frequency": 96, "version": 48, "output_frequency": 97,
            "status_a": 17, "status_b": 2, "model": 75, "model_number": 104,
            "frame": [42, 198, 135, 135, 96, 48, 97, 0, 0, 17, 2, 75, 104, 0, 0, 0],
        }
        assert stale["status"] == "timeout" and stale["polling"] is False
        assert stale["data"]["age_ms"] == 1000
        assert stale["data"]["raw"] == valid["data"]["raw"]
        print("UPS polling and JSON tests passed")


if __name__ == "__main__":
    main()
