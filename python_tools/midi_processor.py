import mido
import serial
import time

# Arduino seri portu aç
ser = serial.Serial("COM3", 115200)
time.sleep(2)

mid = mido.MidiFile("Fur Elise.mid")

for msg in mid.play():
    if msg.type == "note_on" and msg.velocity > 0:
        note = msg.note          # hangi nota (60 = Middle C)
        channel = msg.channel    # MIDI kanalı
        velocity = msg.velocity  # nota şiddeti
        duration = msg.time      # mesajlar arası süre (saniye)

        # send to ardunio
        command = f"C{channel}:N{note}:D{duration:.3f}\n"
        ser.write(command.encode("utf-8"))

    elif msg.type == "note_off" or (msg.type == "note_on" and msg.velocity == 0):
        note = msg.note
        channel = msg.channel
        duration = msg.time

        command = f"C{channel}:OFF:N{note}\n"
        ser.write(command.encode("utf-8"))
