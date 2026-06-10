import serial
import serial.tools.list_ports

def find_stm32_port():
    for port in serial.tools.list_ports.comports():
        if "STM32" in port.description or "USB Serial" in port.description:
            return port.device
    # fallback: pick the first available serial port
    return serial.tools.list_ports.comports()[0].device

PORT = find_stm32_port()
BAUDRATE = 921600

def main():
    try:
        ser = serial.Serial(PORT, BAUDRATE, timeout=1)
        print(f"Listening on {PORT} at {BAUDRATE} baud...\n")

        while True:
            if ser.in_waiting > 0:
                data = ser.readline()  # reads until newline (\n)
                
                try:
                    print(data.decode('utf-8').strip())
                except UnicodeDecodeError:
                    print(data)  # fallback for binary data

    except serial.SerialException as e:
        print(f"Error: {e}")

    except KeyboardInterrupt:
        print("\nStopped by user")

    finally:
        if 'ser' in locals() and ser.is_open:
            ser.close()

if __name__ == "__main__":
    main()