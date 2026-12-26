import time
import psutil
import serial

PORT = "COM3"  # Change to your UNO R4's COM port
BAUD = 115200

ser = serial.Serial(PORT, BAUD, timeout=1)
time.sleep(2)

print(f"Streaming stats to {PORT}... Press Ctrl+C to stop.")

try:
    while True:
        cpu = int(psutil.cpu_percent(interval=1))
        ram = int(psutil.virtual_memory().percent)

        pkt_type = 0x01
        pkt_len = 0x02
        checksum = pkt_type ^ pkt_len ^ cpu ^ ram

        packet = bytes([0xAA, pkt_type, pkt_len, cpu, ram, checksum])
        ser.write(packet)
except KeyboardInterrupt:
    ser.close()
