import serial
import time
import speech_recognition as sr

# Change this to your ESP32 COM port
SERIAL_PORT = "COM3"
BAUD_RATE = 115200

def main():
    try:
        esp32 = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
        time.sleep(2)
        print(f"Connected to ESP32 on {SERIAL_PORT}")
    except Exception as e:
        print("Could not open serial port:", e)
        return

    recognizer = sr.Recognizer()
    mic = sr.Microphone()

    print("Desk Buddy voice system started.")
    print("Speak your question clearly.")
    print("Press Ctrl+C to stop.\n")

    while True:
        try:
            with mic as source:
                recognizer.adjust_for_ambient_noise(source, duration=1)
                print("Listening...")
                audio = recognizer.listen(source, timeout=None, phrase_time_limit=8)

            print("Recognizing...")
            text = recognizer.recognize_google(audio)
            text = text.strip()

            print("You said:", text)

            # Send spoken question to ESP32
            esp32.write((text + "\n").encode("utf-8"))
            print("Question sent to ESP32.\n")

            # Optional small delay
            time.sleep(1)

        except sr.UnknownValueError:
            print("Could not understand audio.\n")

        except sr.RequestError as e:
            print("Speech recognition service error:", e, "\n")

        except KeyboardInterrupt:
            print("\nStopped by user.")
            break

        except Exception as e:
            print("Error:", e, "\n")

if __name__ == "__main__":
    main()