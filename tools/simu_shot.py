#!/usr/bin/env python3
"""Drive the simulator headless and save 466x466 screenshots of the round display.

Usage (from the repository root, with pyzmq, mss and pillow installed):
    xvfb-run -a -s "-screen 0 800x600x24" .venv/bin/python tools/simu_shot.py OUT_DIR STEP...

Steps: shot:NAME  log:NAME  wait:SECONDS  home  ok  prev  next  hold:BUTTON:SECONDS  imu:X:Y:Z (g)
       key:NAME:SECONDS  keydown:NAME  keyup:NAME (movements of simu/README.md)
       touch:X:Y:SECONDS (a finger, 0-465)  swipe:X1:Y1:X2:Y2
       drag:X1:Y1:X2:Y2:SECONDS (the finger stays there) lift
       wifi:SIGNAL (off, low, medium, high, failed)
SIMU_SHOT_STORAGE names a folder with files to start from, such as nvs_KEY.txt. It is not changed.
SIMU_SHOT_KEEP names a folder where the files are copied at the end, to start from them another time.
SIMU_SHOT_GUIDE=1 starts from the touch guide of the first start.
SIMU_BINARY is another build of the simulator to run.
Buttons are pressed through the simulator's ZeroMQ debugger endpoint.
The simulator does not exercise radio, IR, heap or power consumption.
"""
from __future__ import annotations

import os
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import mss
import zmq
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
BUTTONS = {"home": "power", "ok": "a", "prev": "b", "next": "c"}
SIZE = 466


class Simulator:
    def __init__(self, storage: str) -> None:
        self.dir = tempfile.TemporaryDirectory()
        if "SIMU_SHOT_STORAGE" in os.environ:
            shutil.copytree(os.environ["SIMU_SHOT_STORAGE"], storage, dirs_exist_ok=True)
        if "SIMU_SHOT_GUIDE" not in os.environ:
            (Path(storage) / "nvs_touch_guide.txt").write_text("seen")
        endpoint = f"ipc://{self.dir.name}/debugger"
        env = dict(
            os.environ,
            CHAIN_CAPTAIN_DEBUGGER_ENDPOINT=endpoint,
            CHAIN_CAPTAIN_SIMU_STORAGE_DIR=storage,
            SDL_AUDIODRIVER="dummy",
        )
        self.log = open(Path(storage) / "simulator.log", "wb")
        self.process = subprocess.Popen(
            ["stdbuf", "-oL", os.environ.get("SIMU_BINARY", ROOT / "simu/build/chain_captain_simulator")],
            cwd=storage, env=env, stdout=self.log, stderr=subprocess.STDOUT,
        )
        self.context = zmq.Context()
        self.socket = self.context.socket(zmq.REQ)
        self.socket.setsockopt(zmq.LINGER, 0)
        self.socket.setsockopt(zmq.RCVTIMEO, 5000)
        self.socket.connect(endpoint)
        self.send("ping")

    def send(self, kind: str, data: dict | None = None) -> None:
        message = {"version": 1, "id": "shot", "type": kind}
        if data is not None:
            message["data"] = data
        self.socket.send_json(message)
        reply = self.socket.recv_json()
        if not reply.get("ok"):
            raise RuntimeError(f"{kind}: {reply}")

    def press(self, button: str, seconds: float = 0.12) -> None:
        for pressed in (True, False):
            self.send("button", {"button": BUTTONS[button], "pressed": pressed})
            time.sleep(seconds if pressed else 0.12)

    def alive(self) -> bool:
        return self.process.poll() is None

    def close(self) -> None:
        self.process.terminate()
        try:
            self.process.wait(5)
        except subprocess.TimeoutExpired:
            self.process.kill()
        self.log.close()


class Keyboard:
    """Real key presses in the window, for the movements listed in simu/README.md. Needs python-xlib."""

    def __init__(self) -> None:
        from Xlib import XK, display

        self.xk = XK
        self.display = display.Display()
        # Without a window manager nobody gives the focus to the window.
        for window in self.display.screen().root.query_tree().children:
            window.set_input_focus(1, 0)
        self.display.sync()

    def change(self, name: str, pressed: bool) -> None:
        from Xlib import X
        from Xlib.ext import xtest

        code = self.display.keysym_to_keycode(self.xk.string_to_keysym(name))
        xtest.fake_input(self.display, X.KeyPress if pressed else X.KeyRelease, code)
        self.display.sync()


class Finger:
    """The mouse in the window, that SDL puts in the middle. Needs python-xlib."""

    def __init__(self) -> None:
        from Xlib import display

        self.display = display.Display()
        screen = self.display.screen()
        self.left = (screen.width_in_pixels - SIZE) // 2
        self.top = (screen.height_in_pixels - SIZE) // 2

    def move(self, x: int, y: int) -> None:
        from Xlib import X
        from Xlib.ext import xtest

        xtest.fake_input(self.display, X.MotionNotify, x=self.left + x, y=self.top + y)
        self.display.sync()

    def down(self, pressed: bool) -> None:
        from Xlib import X
        from Xlib.ext import xtest

        xtest.fake_input(self.display, X.ButtonPress if pressed else X.ButtonRelease, 1)
        self.display.sync()

    def touch(self, x: int, y: int, seconds: float) -> None:
        self.move(x, y)
        time.sleep(0.05)
        self.down(True)
        time.sleep(seconds)
        self.down(False)
        time.sleep(0.12)

    def swipe(self, x1: int, y1: int, x2: int, y2: int) -> None:
        self.move(x1, y1)
        time.sleep(0.05)
        self.down(True)
        for step in range(1, 9):
            self.move(x1 + (x2 - x1) * step // 8, y1 + (y2 - y1) * step // 8)
            time.sleep(0.015)
        self.down(False)
        time.sleep(0.12)

    def drag(self, x1: int, y1: int, x2: int, y2: int, seconds: float) -> None:
        self.move(x1, y1)
        time.sleep(0.05)
        self.down(True)
        time.sleep(0.03)
        steps = max(1, round(seconds / 0.01))
        for step in range(1, steps + 1):
            self.move(x1 + (x2 - x1) * step // steps, y1 + (y2 - y1) * step // steps)
            time.sleep(0.01)


def screenshot(path: Path) -> None:
    with mss.MSS() as screen:
        frame = screen.grab(screen.monitors[0])
    image = Image.frombytes("RGB", frame.size, frame.rgb)
    # Without a window manager SDL places the borderless window on a black root.
    box = image.getbbox()
    if box is None:
        raise RuntimeError("the simulator window is not visible")
    if (box[2] - box[0], box[3] - box[1]) != (SIZE, SIZE):
        # A dark app, such as Night Clock, cannot be told from the root. SDL centers the window.
        left, top = (image.width - SIZE) // 2, (image.height - SIZE) // 2
        if box[0] < left or box[1] < top or box[2] > left + SIZE or box[3] > top + SIZE:
            raise RuntimeError(f"unexpected window area {box}")
        box = (left, top, left + SIZE, top + SIZE)
    image.crop(box).save(path, optimize=True)


def main() -> None:
    output = Path(sys.argv[1])
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as storage:
        simulator = Simulator(storage)
        try:
            time.sleep(1.5)
            keyboard = None
            finger = None
            for step in sys.argv[2:]:
                name, *args = step.split(":")
                if name == "shot":
                    screenshot(output / f"{args[0]}.png")
                elif name == "log":
                    log = Path(storage) / "simulator.log"
                    (output / f"{args[0]}.log").write_bytes(log.read_bytes())
                elif name == "wait":
                    time.sleep(float(args[0]))
                elif name == "hold":
                    simulator.press(args[0], float(args[1]))
                elif name == "imu":
                    x, y, z = map(float, args)
                    simulator.send("imu", {"accel_x": x, "accel_y": y, "accel_z": z,
                                           "gyro_x": 0, "gyro_y": 0, "gyro_z": 0})
                elif name in ("key", "keydown", "keyup"):
                    keyboard = keyboard or Keyboard()
                    if name != "keyup":
                        keyboard.change(args[0], True)
                    if name == "key":
                        time.sleep(float(args[1]))
                    if name != "keydown":
                        keyboard.change(args[0], False)
                elif name in ("touch", "swipe", "drag", "lift"):
                    finger = finger or Finger()
                    if name == "touch":
                        finger.touch(int(args[0]), int(args[1]), float(args[2]))
                    elif name == "drag":
                        finger.drag(*map(int, args[:4]), float(args[4]))
                    elif name == "lift":
                        finger.down(False)
                    else:
                        finger.swipe(*map(int, args))
                elif name == "wifi":
                    simulator.send("status", {"level": 80, "voltage_mv": 3950, "input_voltage_mv": 5000,
                                              "power_source": "type_c", "charging": True,
                                              "charging_enabled": True, "wifi_signal": args[0]})
                else:
                    simulator.press(name)
                if not simulator.alive():
                    raise RuntimeError(f"the simulator exited after {step}")
        finally:
            simulator.close()
            if "SIMU_SHOT_KEEP" in os.environ:
                shutil.copytree(storage, os.environ["SIMU_SHOT_KEEP"], dirs_exist_ok=True)


if __name__ == "__main__":
    main()
