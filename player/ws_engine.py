"""9600 baud MIDI bridge for ws_midi_synth.fx (mido, python-rtmidi, pyserial)."""
import argparse
from collections import Counter
from datetime import datetime
from pathlib import Path
from queue import Queue, Empty
import time
import mido
import serial
from serial.tools import list_ports


def choose(label, items):
    if not items:
        raise SystemExit("No " + label)
    for i, item in enumerate(items):
        print(i, item)
    s = input(label + " number: ").strip()
    if not s.isdecimal() or int(s) >= len(items):
        raise SystemExit("Invalid selection")
    return items[int(s)]


class Bridge:
    def __init__(self, port, byte_ms=0):
        self.port = port
        self.byte_gap = byte_ms / 1000
        self.ready = 0
        self.sent = Counter()
        self.pending = {}

    def write(self, data):
        # Optional spacing within a message for receivers with little buffering.
        packet = bytes(data)
        chunks = (packet,) if not self.byte_gap else (packet[:1], packet[1:2], packet[2:])
        for chunk in chunks:
            delay = self.ready - time.perf_counter()
            if delay > 0:
                time.sleep(delay)
            if self.port.write(chunk) != len(chunk):
                raise IOError("Incomplete serial write")
            self.ready = time.perf_counter() + (self.byte_gap or 0.005)
        op = data[0] & 240
        label = {128: "OFF", 144: "ON" if data[2] else "OFF", 224: "Bend"}.get(op)
        self.sent[label or "CC" + str(data[1])] += 1

    def flush(self):
        for packet in self.pending.values():
            self.write(packet)
        self.pending.clear()

    def receive(self, msg):
        if getattr(msg, "channel", 16) >= 4:
            return
        ch = msg.channel
        if msg.type == "control_change":
            if msg.control in (1, 2):
                key = (ch, msg.control)
                # A zero breath separates articulations even in a single batch.
                if msg.control == 2 and (not msg.value or
                        (key in self.pending and not self.pending[key][2])):
                    self.flush()
                self.pending[key] = msg.bytes()
                return
            if msg.control not in (120, 123):
                return
        elif msg.type == "pitchwheel":
            self.pending[ch, "bend"] = msg.bytes()
            return
        elif msg.type not in ("note_on", "note_off"):
            return
        self.flush()
        self.write(msg.bytes())

    def drain(self, inbox):
        for i in range(64):
            try:
                self.receive(inbox.get(timeout=0.004 if not i else 0))
            except Empty:
                break
        self.flush()


class LiveBridge(Bridge):
    """Pace live controls per channel while retaining all four MIDI channels."""
    def __init__(self, port, byte_ms=0):
        super().__init__(port, byte_ms)
        self.due = {}
        self.latest = {}

    def flush(self):
        for key in list(self.pending):
            packet = self.pending[key]
            kind = key[1]
            value = (int((packet[2]*128+packet[1]-8192)/64)
                     if kind == "bend" else packet[2])
            # Never delay breath-off or the first positive breath after it.
            edge = kind == 2 and (value == 0 or not self.latest.get(key))
            if not edge and time.perf_counter() < self.due.get(key, 0):
                continue
            del self.pending[key]
            if self.latest.get(key) == value and not edge:
                continue
            self.write(packet)
            self.latest[key] = value
            self.due[key] = time.perf_counter() + (.020 if kind == 2 else .050)

    def receive(self, msg):
        if msg.type == "control_change" and msg.control in (120, 123):
            for kind in (1, 2, "bend"):
                key = (msg.channel, kind)
                self.pending.pop(key, None)
                self.latest.pop(key, None)
                self.due.pop(key, None)
        super().receive(msg)


class LayerBridge(Bridge):
    """Reserve wire time for note edges. Keep only the latest continuous data."""
    def __init__(self, port, byte_ms=2):
        super().__init__(port, byte_ms)
        self.due = {}
        self.latest = {}
        self.breath = None
        self.keys = set()
        self.trace = []
        self.start = time.perf_counter()

    def write(self, data):
        super().write(data)
        if len(self.trace) < 80:
            elapsed = round((time.perf_counter() - self.start)*1000)
            self.trace.append(f"{elapsed:6} ms  {bytes(data).hex(' ')}")
        # Four pitch/envelope updates are needed immediately after Note On.
        if data[0] == 144 and data[2]:
            self.ready = max(self.ready, time.perf_counter()+0.005)

    def receive(self, msg):
        if getattr(msg, "channel", None) != 0:
            return
        if msg.type == "control_change":
            cc = msg.control
            if cc == 2:
                self.breath = msg.value
                if not msg.value:
                    self.pending.pop(2, None)
                    if self.latest.get(2) != 0:
                        self.write(msg.bytes())
                    self.latest[2] = 0
                    self.due[2] = 0
                elif self.keys:
                    self.pending[2] = msg.bytes()
            elif cc == 1:
                self.pending[1] = msg.bytes()
            elif cc in (120, 123):
                self.pending.clear()
                self.keys.clear()
                self.breath = None
                self.latest.clear()
                self.write(msg.bytes())
        elif msg.type == "pitchwheel":
            self.pending[224] = msg.bytes()
        elif msg.type == "note_on" and msg.velocity:
            # For a new phrase the velocity is a usable first breath sample.
            # Send CC2 as well so subsequent changes remain authoritative.
            velocity = self.breath or msg.velocity
            self.write((144, msg.note, velocity))
            self.keys.add(msg.note)
            if self.breath:
                self.pending[2] = (176, 2, self.breath)
            else:
                self.latest.pop(2, None)
        elif msg.type in ("note_on", "note_off"):
            self.write((128, msg.note, 0))
            self.keys.discard(msg.note)
            if not self.keys:
                self.pending.pop(2, None)

    def flush(self):
        for key, period in ((2, .020), (224, .050), (1, .050)):
            if key not in self.pending or time.perf_counter() < self.due.get(key, 0):
                continue
            packet = self.pending.pop(key)
            value = int((packet[2]*128+packet[1]-8192)/64) if key == 224 else packet[2]
            if self.latest.get(key) == value:
                continue
            self.write(packet)
            self.latest[key] = value
            self.due[key] = time.perf_counter() + period
            break


def demo(tx, mode):
    if mode == "tongue":
        for i in range(12):
            tx.write([176, 2, 0])
            time.sleep(.10)
            tx.write([144, 60, 96])
            time.sleep(.090)
            if i % 2:
                tx.write([176, 2, 110])
            time.sleep(.13)
            tx.write([176, 2, 0])
            tx.write([128, 60, 0])
            time.sleep(.30)
    elif mode in ("poly", "multi"):
        for j, key in enumerate((60, 64, 67, 71)):
            tx.write([0x90 + (j if mode == "multi" else 0), key, 94])
            time.sleep(.2)
        time.sleep(1.5)
        for j, key in enumerate((60, 64, 67, 71)):
            tx.write([0x80 + (j if mode == "multi" else 0), key, 0])
            time.sleep(.2)
    elif mode == "attack":
        for _ in range(20):
            tx.write([0xb0, 2, 100])
            tx.write([0x90, 60, 100])
            time.sleep(.14)
            tx.write([0x80, 60, 0])
            time.sleep(.26)
    else:
        # Three overlapping transitions, one tongue, and a final bend.
        tx.write([0xb0, 2, 95])
        previous = None
        for key in (60, 64, 67, 72):
            tx.write([0x90, key, 95])
            if previous is not None:
                tx.write([0x80, previous, 0])
            previous = key
            time.sleep(.55)
        tx.write([0xb0, 2, 0])
        tx.write([0x80, 72, 0])
        time.sleep(.3)
        tx.write([0xb0, 2, 95])
        tx.write([0x90, 72, 95])
        for value in (64, 80, 96, 112, 127, 112, 96, 80, 64):
            tx.write([0xe0, 0, value])
            time.sleep(.11)
        tx.write([0x80, 72, 0])


def main():
    import msvcrt
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--layer", action="store_true", help="Wind controller CH1, prioritize attacks and pace continuous controls")
    p.add_argument("--byte-ms", type=int, choices=(0,2,3), default=None, help="optional pacing within each MIDI message")
    p.add_argument("--manual", action="store_true", help=argparse.SUPPRESS)
    p.add_argument("--test", choices=("legato", "attack", "poly", "multi", "tongue"))
    args = p.parse_args()
    name = "TEST " + args.test if args.test else None
    if not args.test:
        name = choose("MIDI input", mido.get_input_names())
    print(name)
    device = choose("ExtFriend COM", list_ports.comports()).device
    inbox = Queue()
    with serial.Serial(device, 9600, write_timeout=1) as port:
        layer = args.layer or args.test == "tongue"
        gap = args.byte_ms if args.byte_ms is not None else (2 if layer or "ewi" in name.casefold() else 0)
        tx = LayerBridge(port, gap) if layer else LiveBridge(port, gap)
        print(f"{'LAYER' if layer else 'LIVE'}  byte_ms={gap}")
        input("Start the synth (ws_midi_synth.fx) and select the WS mode. Enter to start. ")
        try:
            if args.test:
                demo(tx, args.test)
            else:
                with mido.open_input(name, callback=inbox.put):
                    print("Ready. Q or Ctrl+C to stop.")
                    while not (msvcrt.kbhit() and msvcrt.getwch().lower() == "q"):
                        tx.drain(inbox)
        except KeyboardInterrupt:
            pass
        finally:
            tx.pending.clear()
            report = f"{datetime.now():%Y-%m-%d %H:%M:%S} {name} {dict(tx.sent)}"
            for ch in range(4):
                tx.write([0xb0 + ch, 123, 0])
            port.flush()
            report += f" {'LAYER' if layer else 'LIVE'} byte_ms={gap}"
            if layer:
                Path(__file__).with_name("ws_layer_trace.log").write_text(
                    report + "\n" + "\n".join(tx.trace) + "\n", encoding="utf-8")
            print(report, "- press B on WS for counts")
            with Path(__file__).with_suffix(".log").open("a", encoding="utf-8") as out:
                out.write(report + "\n")
    input("Enter to close. ")


if __name__ == "__main__":
    main()




