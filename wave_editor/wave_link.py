"""WS MIDI SYNTH bank link v2. Only the dedicated receiver accepts writes."""
import binascii
import time
from build_bank import validated

HELLO = bytes((240,125,87,50,247))


def frame(rows):
    entries = validated(rows)
    data = bytes([len(entries)]) + b"".join(
        name.encode("ascii").ljust(8,b"\0")+wave for name,wave in entries)
    crc = binascii.crc_hqx(data,65535)
    return (data+crc.to_bytes(2,"little")).hex().upper().encode("ascii")+b"\n"


def send(port, packet, progress=lambda n: None, sleep=time.sleep):
    def paced(data):
        for i,v in enumerate(data):
            if port.write(bytes([v])) != 1:
                raise IOError("シリアル送信が中断されました。実機の表示を確認してください。")
            if i%32==0 and len(data)>32:
                progress(i*100//len(data))
            sleep(.003)
        port.flush()

    port.reset_input_buffer()
    paced(HELLO)
    if port.read(4)!=b"WS2!":
        raise IOError("応答がありません。COMと対応FXを確認し、本体で B → A を押して WAITING にしてください。")
    paced(packet)
    response = port.read(4)
    if response==b"IO2!":
        raise IOError("保存できません。ram0 の空き容量を確認してください。")
    if response==b"ER2!":
        raise IOError("受信データにエラーがあります。本体でAを押して再送してください。")
    if response!=b"OK2!":
        raise IOError("保存応答を確認できません。実機で SAVED と表示されたか確認してください。")
    progress(100)


def transfer(device, packet, progress):
    import serial
    with serial.Serial(device,9600,timeout=3,write_timeout=2) as port:
        time.sleep(.25)
        send(port,packet,progress)
