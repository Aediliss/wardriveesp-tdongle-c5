#!/usr/bin/env python3
"""Talk to a running WardriveESP board over its USB session (PROTOCOL.md "USB"), no reset, no download mode.

  wdusb.py PORT caps                     open a session, print WD:CAPS
  wdusb.py PORT cmd "led test" [secs]    run commands (several allowed, ';'-separated), print what comes back
  wdusb.py PORT ota app.bin              firmware update over USB (the app image, not the merged one)
  wdusb.py PORT log [secs]               plain log text (no session, no reset)

Needs pyserial (esptool's venv has it). None of these reset the board. A session (caps/cmd/ota) takes it off
Bluetooth while open, so a linked phone drops until it relinks by itself afterwards."""
import os, sys, time
import serial


def open_port(port):
    # Native USB-Serial-JTAG resets the chip while RTS is asserted with DTR deasserted. The OS asserts both on open and
    # pyserial would drop DTR first (a reset), so open with both asserted, then drop RTS before DTR.
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, 115200, 0.2
    s.write_timeout = 5   # a board that stops reading fails the write instead of hanging the tool
    s.dtr = True
    s.rts = True
    s.open()
    s.rts = False
    s.dtr = False
    return s



class Lines:
    def __init__(self, s):
        self.s, self.buf = s, b""

    def read(self, timeout):
        end = time.time() + timeout
        while time.time() < end:
            if b"\n" in self.buf:
                line, self.buf = self.buf.split(b"\n", 1)
                return line.rstrip(b"\r").decode(errors="replace")
            self.buf += self.s.read(512)
        return None


def send(s, line):
    s.write((line + "\n").encode())
    s.flush()


def hello(s, rd, quiet=False):
    for _ in range(15):
        send(s, "wdusb hello")
        end = time.time() + 1.0
        while time.time() < end:
            ln = rd.read(0.2)
            if ln and ln.startswith("WD:CAPS"):
                if not quiet:
                    print(ln)
                return ln
    sys.exit("no WD:CAPS: is WardriveESP running on this port?")


def run_cmds(s, rd, cmds, secs):
    for c in cmds:
        send(s, c.strip())
        time.sleep(0.15)
    end = time.time() + secs
    while time.time() < end:
        ln = rd.read(0.2)
        if ln and not ln.startswith(("WD:AP ", "WD:BT ", "WD:CLIENT ")):
            print(ln)


def ota(s, rd, path):
    img = open(path, "rb").read()
    send(s, "stop")
    t = time.time() + 3
    while time.time() < t:
        ln = rd.read(0.2)
        if ln and ln.startswith("WD:END"):
            break
    send(s, f"ota begin {len(img)}")
    window = None
    t = time.time() + 15
    while time.time() < t and window is None:
        ln = rd.read(0.2)
        if not ln:
            continue
        if ln.startswith("WD:OTA error"):
            sys.exit(ln)
        if ln.startswith("WD:OTA ready"):
            window = int(dict(kv.split("=") for kv in ln.split()[2:] if "=" in kv)["window"])
    if window is None:
        sys.exit("no WD:OTA ready")
    print(f"sending {len(img)} bytes, window {window}")
    sent, acked, chunk, t0 = 0, 0, 1024, time.time()
    last_ack = time.time()
    while acked < len(img):
        while sent < len(img) and sent - acked < window:
            n = min(chunk, len(img) - sent, window - (sent - acked))
            s.write(img[sent:sent + n])
            sent += n
        ln = rd.read(0.5)
        if ln and ln.startswith("WD:OTA ack="):
            acked = int(ln.split("=")[1].split()[0])
            last_ack = time.time()
            print(f"\r  {acked * 100 // len(img):3d}%  {acked}/{len(img)}", end="", flush=True)
        elif ln and ln.startswith("WD:OTA error"):
            sys.exit("\n" + ln)
        if time.time() - last_ack > 15:
            sys.exit("\nno ack for 15 s")
    print(f"\n  {len(img) / (time.time() - t0) / 1024:.1f} KB/s")
    send(s, "ota end")
    t = time.time() + 30
    while time.time() < t:
        ln = rd.read(0.3)
        if ln and ln.startswith("WD:OTA"):
            print(ln)
            if "done" in ln:
                return
            if "error" in ln:
                sys.exit(1)
    sys.exit("no WD:OTA done")


def main():
    try:
        run()
    except serial.SerialTimeoutException:
        sys.exit("the board stopped reading for 5 s: aborted (its running firmware is untouched)")


def run():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    port, what = sys.argv[1], sys.argv[2]
    s = open_port(port)
    rd = Lines(s)
    if what == "log":
        secs = float(sys.argv[3]) if len(sys.argv) > 3 else 10
        end = time.time() + secs
        while time.time() < end:
            ln = rd.read(0.2)
            if ln is not None:
                print(ln)
        return
    hello(s, rd, quiet=what != "caps")
    try:
        if what == "caps":
            pass
        elif what == "cmd":
            run_cmds(s, rd, sys.argv[3].split(";"), float(sys.argv[4]) if len(sys.argv) > 4 else 3)
        elif what == "ota":
            ota(s, rd, sys.argv[3])
            return
        else:
            sys.exit(__doc__)
    finally:
        try:
            send(s, "wdusb bye")
        except Exception:
            pass


if __name__ == "__main__":
    main()
