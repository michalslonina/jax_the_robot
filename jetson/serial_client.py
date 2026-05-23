"""
Jax the Robot — Jetson Serial Client

Sends motor commands to the Arduino over USB Serial.
The Arduino must be running arduino/motor_controller/motor_controller.ino.

Usage:
    python3 serial_client.py              # interactive demo
    from serial_client import JaxMotors  # import in your own agent

Requirements:
    pip3 install pyserial
"""

import json
import time
import serial
import serial.tools.list_ports


BAUD_RATE = 115200
COMMAND_TIMEOUT = 1.0  # seconds to wait for Arduino ACK


def find_arduino_port() -> str | None:
    """Return the first serial port that looks like an Arduino Uno."""
    for port in serial.tools.list_ports.comports():
        desc = (port.description or "").lower()
        manufacturer = (port.manufacturer or "").lower()
        if "arduino" in desc or "arduino" in manufacturer or "ch340" in desc or "cp210" in desc:
            return port.device
    return None


class JaxMotors:
    def __init__(self, port: str | None = None, baud: int = BAUD_RATE):
        if port is None:
            port = find_arduino_port()
        if port is None:
            raise RuntimeError("Arduino not found. Pass port= explicitly or check USB connection.")
        self._ser = serial.Serial(port, baud, timeout=COMMAND_TIMEOUT)
        time.sleep(2)  # wait for Arduino to reset after serial open

    def _send(self, payload: dict) -> dict:
        line = json.dumps(payload) + "\n"
        self._ser.write(line.encode())
        self._ser.flush()
        response = self._ser.readline().decode().strip()
        return json.loads(response) if response else {}

    def move(self, left: int, right: int) -> dict:
        """Drive motors. Speed range: -255 (reverse) to 255 (forward)."""
        left  = max(-255, min(255, int(left)))
        right = max(-255, min(255, int(right)))
        return self._send({"cmd": "move", "left": left, "right": right})

    def forward(self, speed: int = 200) -> dict:
        return self.move(speed, speed)

    def backward(self, speed: int = 200) -> dict:
        return self.move(-speed, -speed)

    def turn_left(self, speed: int = 200) -> dict:
        return self.move(-speed, speed)

    def turn_right(self, speed: int = 200) -> dict:
        return self.move(speed, -speed)

    def stop(self) -> dict:
        return self._send({"cmd": "stop"})

    def close(self):
        self.stop()
        self._ser.close()

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()


if __name__ == "__main__":
    print("Jax Motors — interactive demo")
    with JaxMotors() as jax:
        print("forward  ->", jax.forward(speed=180))
        time.sleep(1)
        print("turn left ->", jax.turn_left(speed=150))
        time.sleep(0.5)
        print("stop     ->", jax.stop())
