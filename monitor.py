#!/usr/bin/env python3
# Auto-reconnecting serial monitor for ESP32
# Usage: python3 monitor.py

import serial
import sys
import time
import threading
import glob

PORT    = "/dev/cu.usbserial-10"
BAUD    = 115200
TIMEOUT = 0.1

def find_port():
    """Return the port if it exists, else None."""
    candidates = glob.glob("/dev/cu.usbserial-*")
    if PORT in candidates:
        return PORT
    # fallback: return the first usbserial device found
    return candidates[0] if candidates else None

def send_loop(ser):
    """Read keyboard input and send to ESP32."""
    while True:
        try:
            line = input()
            ser.write((line + "\n").encode())
        except EOFError:
            break
        except Exception:
            break

def main():
    print("=" * 50)
    print("  ESP32 Auto-Reconnect Serial Monitor")
    print("  Port:", PORT, " | Baud:", BAUD)
    print("  Unplug/replug anytime — will reconnect")
    print("  Ctrl+C to quit")
    print("=" * 50)

    while True:
        port = find_port()
        if not port:
            print("\r[waiting for ESP32 to connect...]   ", end="", flush=True)
            time.sleep(0.5)
            continue

        try:
            time.sleep(0.3)  # let port settle after appearing
            with serial.Serial(port, BAUD, timeout=TIMEOUT, exclusive=True) as ser:
                print(f"\n[connected: {port}]\n")

                # Start sender thread
                t = threading.Thread(target=send_loop, args=(ser,), daemon=True)
                t.start()

                # Read loop
                while True:
                    try:
                        raw = ser.readline()
                        if raw:
                            # strip ANSI color codes for clean output
                            text = raw.decode("utf-8", errors="replace").rstrip()
                            print(text)
                    except serial.SerialException:
                        print("\n[disconnected — waiting for ESP32...]\n")
                        break

        except (serial.SerialException, OSError) as e:
            print(f"\r[cannot open {port}, retrying...]   ", end="", flush=True)
            time.sleep(0.5)
        except KeyboardInterrupt:
            print("\n[monitor closed]")
            sys.exit(0)

if __name__ == "__main__":
    main()
