# Jax the Robot — Architecture

A robot built with love (and a bit of soldering).

## Hardware Overview

```
┌─────────────────────────────────────────────────────────┐
│                  NVIDIA Jetson Nano P3450                │
│                  (Brain — AI / Vision)                   │
│                                                         │
│   ┌──────────────┐      ┌────────────────────────────┐  │
│   │  Camera Agent│      │     Navigation Agent        │  │
│   │  (perception)│─────▶│  (planning + decisions)     │  │
│   └──────────────┘      └────────────┬───────────────┘  │
│        ▲                             │ USB Serial        │
│        │ CSI                         ▼                   │
└────────┼─────────────────────────────┼───────────────────┘
         │                             │
┌────────┴──────┐           ┌──────────┴──────────────────┐
│  RPi Camera   │           │       Arduino Uno R3         │
│  Module       │           │   (Motor Controller)         │
└───────────────┘           │                             │
                            │  ┌──────────────────────┐   │
                            │  │  MH 4-way Servo Shield│   │
                            │  └──────┬───┬───┬───┬───┘   │
                            └─────────┼───┼───┼───┼───────┘
                                      │   │   │   │
                                     M1  M2  M3  M4
                                   (4x DC Motors — drive wheels)
```

---

## Components

### NVIDIA Jetson Nano P3450
- Role: central compute unit, runs all AI and high-level logic
- OS: Ubuntu 18.04 / JetPack
- Connects to: Raspberry Pi Camera (CSI), Arduino (USB Serial)
- Runs: Camera Agent, Navigation Agent

### Raspberry Pi Camera Module
- Interface: CSI (Camera Serial Interface) — plugs directly into Jetson Nano CSI-2 port
- Role: primary visual sensor
- Provides: raw video frames to the Camera Agent

### Arduino Uno R3
- Role: real-time motor controller
- Connects to: Jetson Nano via USB Serial
- Listens for: movement commands (JSON or simple byte protocol)
- Controls: MH Servo Shield → DC motors

### MH 4-Way Servo Shield (L293D-based)
- Sits on top of Arduino Uno (stacked)
- Uses 2x L293D ICs + 74HC595 shift register
- Drives 4x DC motors independently (up to 1.2A peak / 600mA continuous per motor, 4.5–25V)
- Uses Arduino pins D3–D8, D11, D12 for motor control; D9–D10 for servos
- Compatible with the AFMotor library

### DC Motors (x4)
- Configuration: differential drive (tank-style) or mecanum, TBD
- Controlled via PWM signals from the servo shield

---

## Software Agents

### Camera Agent
- Runs on: Jetson Nano
- Inputs: raw frames from RPi Camera via CSI (`/dev/video0` or GStreamer pipeline)
- Outputs: processed perception data (object detections, depth estimates, lane info)
- Tech: OpenCV, TensorRT / ONNX for inference

### Navigation Agent
- Runs on: Jetson Nano
- Inputs: perception data from Camera Agent
- Outputs: movement commands sent over USB Serial to Arduino
- Responsibilities: path planning, obstacle avoidance, goal-seeking behaviour

### Motor Control Agent (firmware)
- Runs on: Arduino Uno R3
- Inputs: movement commands from Jetson via USB Serial
- Outputs: PWM signals to MH Servo Shield channels via AFMotor library
- Responsibilities: translating high-level commands (forward, turn, stop) into per-motor duty cycles

---

## Communication

| Link | Protocol | Direction | Notes |
|------|----------|-----------|-------|
| Jetson ↔ RPi Camera | CSI | Camera → Jetson | hardware lane, low latency |
| Jetson ↔ Arduino | USB Serial (115200 baud) | Bidirectional | commands down, telemetry up |
| Arduino ↔ Servo Shield | 74HC595 shift register + L293D | Arduino → Shield | on-board, no external wiring |
| Servo Shield ↔ Motors | PWM | Shield → Motors | per-channel speed + direction |

---

## Serial Protocol (Jetson → Arduino)

Simple newline-terminated JSON over USB Serial at 115200 baud.

```json
{ "cmd": "move", "left": 200, "right": 200 }   // forward
{ "cmd": "move", "left": -200, "right": 200 }  // spin left
{ "cmd": "move", "left": 200, "right": -200 }  // spin right
{ "cmd": "move", "left": 200, "right": 100 }   // curve left
{ "cmd": "stop" }                               // all motors off
```

Speed values are in range `[-255, 255]`. Negative = reverse. The Arduino
firmware (`arduino/motor_controller/motor_controller.ino`) implements this
protocol using the AFMotor library.

See `jetson/serial_client.py` for the Python side.

---

## Motor Shield Library Choice

The MH shield is an L293D clone of the classic Adafruit Motor Shield v1.
Three options were considered:

| Option | Complexity | Notes |
|--------|------------|-------|
| **AFMotor + custom serial** | Low | Best fit — library is built for this shield, ~50 lines of Arduino code |
| ROSSerial | Medium | Good if ROS/navigation stack is added later; no rewiring needed |
| Firmata | High | Doesn't natively support motor shields; requires hacks |

**AFMotor + custom serial** was chosen as the starting point. Migrating to
ROSSerial later is straightforward — same USB cable, same shield.

---

## Open Questions / TODOs

- [ ] Decide motor wiring layout (which shield channel maps to which wheel)
- [ ] Choose final serial protocol (JSON vs compact byte framing)
- [ ] Add ultrasonic sensor for close-range obstacle detection
- [ ] Consider IMU (MPU-6050) on Arduino for odometry
- [ ] Power budget: separate battery for motors vs logic rails?
- [ ] Upgrade path to ROSSerial when navigation stack is needed
