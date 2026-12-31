"""Standard MIDI file player for ws_midi_synth.fx. MIDI channel numbers are 1-based."""
import argparse
from collections import Counter, defaultdict, deque
from itertools import groupby
from math import isfinite
from pathlib import Path
import time

import mido
import serial
from serial.tools import list_ports
from ws_engine import Bridge, choose


def inspect_file(mid):
    if mid.type == 2 or mid.ticks_per_beat <= 0:
        raise ValueError("Use a type 0 or 1 file with ticks per quarter note.")
    notes = defaultdict(list)
    for track in mid.tracks:
        for m in track:
            if m.type == "note_on" and m.velocity:
                notes[m.channel+1].append(m.note)
    if not notes:
        raise ValueError("No notes in file.")
    return notes


def plan(mid, channels, shifts, mode, vibrato=False, live_expression=False,
         pitch_bend=False, direct_expression=False):
    """Render each timestamp as a chord; send only changes to the four voices."""
    if not 1 <= len(channels) <= 4 or len(set(channels)) != len(channels):
        raise ValueError("Choose 1-4 distinct channels.")
    if (pitch_bend or direct_expression) and mode != "multi":
        raise ValueError("Pitch bend and direct expression require MULTI.")
    direct = {}
    source = {ch-1: i for i, ch in enumerate(channels)}
    held = defaultdict(deque)
    active = [dict() for _ in channels]
    pedal = [False] * len(channels)
    volume = [127] * len(channels)
    expression = [127] * len(channels)
    live = set()
    previous = {}
    events = []
    stats = Counter()
    seconds = 0.0
    tempo = 500000
    serial_id = 0

    def timed():
        tick = 0
        for msg in mido.merge_tracks(mid.tracks):
            tick += msg.time
            yield tick, msg

    last_tick = 0
    for tick, group in groupby(timed(), key=lambda e: e[0]):
        changed = set()
        seconds += mido.tick2second(tick-last_tick, mid.ticks_per_beat, tempo)
        last_tick = tick
        for _, msg in group:
            if msg.type == "set_tempo":
                tempo = msg.tempo
                continue
            if getattr(msg, "channel", None) not in source:
                continue
            part = source[msg.channel]
            if msg.type == "pitchwheel" and pitch_bend:
                events.append((seconds, (224+part, *msg.bytes()[1:])))
                stats["bend"] += 1
                continue
            # Monophonic tracks with continuous CC2 levels: preserve file order
            # even when several attacks and controller changes share a tick.
            if direct_expression and msg.type in ("note_on", "note_off", "control_change"):
                if msg.type == "control_change":
                    if msg.control == 1 and vibrato:
                        events.append((seconds, (176+part, 1, msg.value)))
                        stats["cc1"] += 1
                    elif msg.control in (7, 11):
                        (volume if msg.control == 7 else expression)[part] = msg.value
                    elif msg.control in (120,123):
                        if part in direct:
                            events.append((seconds, (128+part, direct.pop(part)[0], 0)))
                        continue
                    else:
                        continue
                    if part not in direct:
                        continue
                else:
                    note = msg.note + shifts[part]
                    if msg.type == "note_off" or not msg.velocity:
                        if part in direct and direct[part][0] == note:
                            events.append((seconds, (128+part, note, msg.velocity)))
                            del direct[part]
                        continue
                    if not 31 <= note <= 127:
                        stats["outside_range"] += 1
                        continue
                    if part in direct:
                        raise ValueError("--direct-expression requires one note per channel")
                    direct[part] = (note, msg.velocity)
                    stats["peak"] = max(stats["peak"], len(direct))
                note, vel = direct[part]
                level = max(1, round(vel * volume[part] * expression[part] / 127**2))
                events.append((seconds, (176+part, 2, level)))
                stats["cc2"] += 1
                if msg.type == "note_on":
                    events.append((seconds, (144+part, note, vel)))
                    stats["attacks"] += 1
                continue
            voices = active[part]
            if msg.type == "control_change":
                cc, value = msg.control, msg.value
                if cc == 1 and vibrato and mode == "multi":
                    events.append((seconds, (176+part, 1, value)))
                    stats["cc1"] += 1
                elif cc == 7:
                    volume[part] = value
                elif cc == 11:
                    expression[part] = value
                    if live_expression and mode == "multi":
                        changed.add(part)
                elif cc == 64:
                    pedal[part] = value >= 64
                    if not pedal[part]:
                        for token in list(voices):
                            if voices[token][2]:
                                del voices[token]
                elif cc in (120, 123):
                    voices.clear()
                    for key in list(held):
                        if key[0] == part:
                            del held[key]
                continue
            if msg.type not in ("note_on", "note_off"):
                continue
            key = part, msg.note
            if msg.type == "note_on" and msg.velocity:
                serial_id += 1
                stats["input"] += 1
                held[key].append(serial_id)
                note = msg.note + shifts[part]
                if not 31 <= note <= 127:
                    stats["outside_range"] += 1
                    continue
                vel = round(msg.velocity * volume[part] * expression[part] / (127*127))
                if vel:
                    voices[serial_id] = [note, vel, False, tick]
            elif held[key]:
                token = held[key].popleft()
                if token in voices:
                    if pedal[part]:
                        voices[token][2] = True
                    else:
                        del voices[token]

        if direct_expression:
            continue
        # Newest attack first. Simultaneous chord notes prefer low-to-high
        # on part 3 (inner accompaniment) and high-to-low otherwise.
        candidates = []
        for i, voices in enumerate(active):
            # Keep tie-breaking stable at later ticks (including tempo changes).
            def priority(token):
                note, _, sustained, attack_tick = voices[token]
                return sustained, -attack_tick, note if i == 2 else -note, -token
            candidates.append(sorted(voices, key=priority))
        current = {}
        # First distribute one note per source, then fill spare POLY slots.
        for depth in range(1 if mode == "multi" else 4):
            for i, rank in enumerate(candidates):
                if len(current) == 4:
                    break
                for token in rank:
                    note, vel, _, _ = active[i][token]
                    slot = (i if mode == "multi" else 0, note)
                    if slot not in current:
                        current[slot] = (token, vel)
                        break
        stats["peak"] = max(stats["peak"], len(current))
        for (ch, note), old in previous.items():
            if (ch, note) not in current or current[ch, note][0] != old[0]:
                events.append((seconds, (128+ch, note, 0)))
                if ch in live:
                    # MULTI CC123 clears the breath override for the next attack.
                    events.append((seconds, (176+ch, 123, 0)))
                    live.remove(ch)
                    stats["resets"] += 1
        for (ch, note), (token, vel) in current.items():
            if ch in changed and previous.get((ch,note)) == (token,vel):
                level = round(active[ch][token][1] * volume[ch] * expression[ch] / 127**2)
                events.append((seconds, (176+ch, 2, level)))
                live.add(ch)
                stats["cc2"] += 1
            if (ch, note) not in previous or previous[ch, note][0] != token:
                events.append((seconds, (144+ch, note, vel)))
                stats["attacks"] += 1
        previous = current
    for ch, (note, _) in direct.items():
        events.append((seconds, (128+ch, note, 0)))
    for ch, note in previous:
        events.append((seconds, (128+ch, note, 0)))
    return events, seconds, stats


def play(tx, events, speed, stop):
    start = time.perf_counter()
    for at, packet in events:
        due = start + at/speed
        while True:
            if stop():
                return False
            remaining = due - time.perf_counter()
            if remaining <= 0:
                break
            time.sleep(min(0.02, remaining))
        tx.write(packet)
    return True


def numbers(value):
    return [int(s) for s in value.split(",")]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("file", type=Path)
    p.add_argument("--mode", choices=("multi", "poly"), default="multi")
    p.add_argument("--channels", type=numbers, help="1-4 source channels in output order, e.g. 1,4,3,6")
    p.add_argument("--shift", type=numbers, help="semitones per source, e.g. 0,12,0,0")
    p.add_argument("--byte-ms", type=int, choices=(0,2,3), default=0, help="space MIDI bytes, 0 keeps original packet timing")
    p.add_argument("--speed", type=float, default=1)
    p.add_argument("--dry-run", action="store_true", help="analyze only, no serial output")
    p.add_argument("--vibrato", action="store_true", help="send CC1 to MULTI parts")
    p.add_argument("--live-expression", action="store_true", help="follow CC11 on held MULTI notes via CC2")
    p.add_argument("--pitch-bend", action="store_true", help="send MULTI pitch wheel events")
    p.add_argument("--direct-expression", action="store_true", help="CC2 before every attack, monophonic MULTI tracks")
    p.add_argument("--gap-ms", type=float, default=0, help="minimum packet interval in milliseconds")
    args = p.parse_args()
    if args.direct_expression and args.live_expression:
        p.error("Choose one expression mode.")
    if not isfinite(args.gap_ms) or args.gap_ms < 0:
        p.error("Invalid packet interval")
    if args.live_expression and args.mode != "multi":
        p.error("--live-expression requires MULTI")
    if args.vibrato and args.mode != "multi":
        p.error("--vibrato requires MULTI")
    if not isfinite(args.speed) or args.speed <= 0:
        p.error("Speed must be positive.")
    try:
        mid = mido.MidiFile(args.file)
        notes = inspect_file(mid)
        print("Source channels / Note On count / range")
        for ch in sorted(notes):
            data = notes[ch]
            print(f"CH{ch:2}  {len(data):5}  {min(data):3}..{max(data)}")
        channels = args.channels or [ch for ch in sorted(notes) if ch != 10][:4]
        if not channels or any(ch not in notes for ch in channels):
            p.error("Specify channels with notes using --channels (CH10 is skipped by default).")
        shifts = args.shift or [0]*len(channels)
        if len(shifts) != len(channels):
            p.error("Supply one --shift value per selected channel.")
        events, length, stats = plan(mid, channels, shifts, args.mode, args.vibrato, args.live_expression,
                                     args.pitch_bend, args.direct_expression)
    except (ValueError, EOFError, OSError) as error:
        p.error(str(error))
    if args.gap_ms:
        ready = 0.0
        for i, (at, packet) in enumerate(events):
            at = max(ready, at)
            events[i] = (at, packet)
            ready = at + args.gap_ms * args.speed / 1000
        if events:
            length = max(length, events[-1][0])
    print(f"{args.mode.upper()}   {length/args.speed:.2f} seconds")
    for i, (ch, shift) in enumerate(zip(channels, shifts)):
        print(f"CH{ch} -> WS {i+1 if args.mode == 'multi' else 'POLY'}   transpose {shift:+}")
    if not events:
        p.error("No playable notes. Check pitch range and channel selection.")
    ready = worst = 0
    for at, _ in events:
        due = at/args.speed
        worst = max(worst, ready-due)
        ready = max(ready, due)+(3*args.byte_ms/1000 or 0.005)
    offs = sum(1 for _, packet in events if packet[0] & 240 == 128)
    print(f"ON {stats['attacks']} OFF {offs} peak {stats['peak']} "
          f"outside range {stats['outside_range']} estimated peak queue {1000*worst:.1f} ms")
    if args.vibrato:
        print("CC1", stats["cc1"])
    if args.pitch_bend:
        print("Pitch bend", stats["bend"])
    if args.live_expression or args.direct_expression:
        print("CC2", stats["cc2"], "resets", stats["resets"])
    if args.dry_run:
        return
    import msvcrt
    device = choose("ExtFriend COM", list_ports.comports()).device
    with serial.Serial(device, 9600, write_timeout=1) as port:
        tx = Bridge(port, args.byte_ms)
        input(f"Select {args.mode.upper()} on ws_midi_synth.fx. Press Enter here. Q to stop. ")
        complete = False
        try:
            if args.pitch_bend or args.direct_expression:
                for ch in range(len(channels)):
                    tx.write((176+ch,120,0))
                    tx.write((176+ch,1,0))
                    tx.write((224+ch,0,64))
            complete = play(tx, events, args.speed,
                            lambda: msvcrt.kbhit() and msvcrt.getwch().lower() == "q")
        except KeyboardInterrupt:
            pass
        finally:
            for ch in range(4):
                tx.write((176+ch, 123 if complete and not args.direct_expression else 120, 0))
                if args.pitch_bend and ch < len(channels):
                    tx.write((224+ch,0,64))
                if args.vibrato and ch < len(channels):
                    tx.write((176+ch, 1, 0))
            port.flush()
        print("Finished" if complete else "Stopped", dict(tx.sent))


if __name__ == "__main__":
    main()


