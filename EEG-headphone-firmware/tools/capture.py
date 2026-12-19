"""Save ADS1299 samples from the USB serial port."""
import argparse
import csv
import time
from pathlib import Path

import serial


def capture(port, output, seconds, mode):
    with serial.Serial(port, 115200, timeout=0.5) as connection:
        time.sleep(1)
        connection.reset_input_buffer()
        connection.write(mode.encode("ascii"))
        deadline = time.monotonic() + seconds
        samples = 0
        skipped = 0
        columns = None
        try:
            with Path(output).open("x", newline="") as file:
                writer = csv.writer(file)
                while time.monotonic() < deadline:
                    line = connection.readline().decode("ascii", errors="replace").strip()
                    if not line:
                        continue
                    if line.startswith("#"):
                        print(line)
                        if any(msg in line for msg in ("unexpected ADC ID",
                                                       "invalid ADC status",
                                                       "no DRDY edge", "register 0x")):
                            break
                    elif line.startswith("sample,time_us,skipped,status,"):
                        columns = line.split(",")
                        writer.writerow(columns)
                    elif columns:
                        row = line.split(",")
                        if len(row) != len(columns):
                            continue
                        try:
                            int(row[0])
                            int(row[1])
                            missed = int(row[2])
                            int(row[3], 16)
                            for value in row[4:]:
                                int(value)
                        except ValueError:
                            continue
                        writer.writerow(row)
                        skipped += missed
                        samples += 1
                file.flush()
        finally:
            connection.write(b"q")

    print(f"{samples} samples saved, {skipped} skipped")
    if not samples:
        raise SystemExit("No ADC samples received. Check the messages above.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("port", help="COM port (Windows) or /dev/ttyACM0 (Linux)")
    parser.add_argument("output", help="new CSV filename")
    parser.add_argument("--seconds", type=float, default=10)
    parser.add_argument("--mode", choices=["test", "short", "bench"], default="test")
    args = parser.parse_args()
    if args.seconds <= 0:
        parser.error("--seconds must be positive")
    if Path(args.output).exists():
        parser.error("output file already exists")
    capture(args.port, args.output, args.seconds,
            {"test": "t", "short": "s", "bench": "a"}[args.mode])
