import serial
import threading
import datetime
import os

PORT     = "COM3"
BAUDRATE = 115200
LOG_FILE = "serial_log.txt"

os.makedirs("logs", exist_ok=True)
log_path = os.path.join("logs", datetime.datetime.now().strftime("%Y%m%d_%H%M%S") + "_" + LOG_FILE)

def timestamp():
    return datetime.datetime.now().strftime("[%H:%M:%S.%f]")[:-3] + "]"

def read_serial(ser):
    with open(log_path, "a", encoding="utf-8") as f:
        while True:
            try:
                line = ser.readline().decode(errors="replace").strip()
                if line:
                    msg = f"{timestamp()} ESP32 >> {line}"
                    print(msg)
                    f.write(msg + "\n")
                    f.flush()
            except Exception as e:
                print(f"[ERROR] {e}")
                break

def main():
    print(f"Membuka {PORT} @ {BAUDRATE} baud...")
    try:
        ser = serial.Serial(PORT, BAUDRATE, timeout=1)
    except Exception as e:
        print(f"Gagal buka port: {e}")
        return

    print(f"Log disimpan ke: {log_path}")
    print("Ketik perintah lalu Enter untuk kirim (contoh: R1 ON, SR1 OFF)")
    print("Ketik 'exit' untuk keluar\n")

    t = threading.Thread(target=read_serial, args=(ser,), daemon=True)
    t.start()

    with open(log_path, "a", encoding="utf-8") as f:
        f.write(f"=== Session dimulai {datetime.datetime.now()} ===\n")

    while True:
        try:
            cmd = input()
            if cmd.lower() == "exit":
                break
            if cmd.strip():
                ser.write((cmd.strip() + "\r\n").encode())
                msg = f"{timestamp()} PC   >> {cmd.strip()}"
                print(msg)
                with open(log_path, "a", encoding="utf-8") as f:
                    f.write(msg + "\n")
        except KeyboardInterrupt:
            break

    ser.close()
    print("Monitor ditutup.")

if __name__ == "__main__":
    main()
