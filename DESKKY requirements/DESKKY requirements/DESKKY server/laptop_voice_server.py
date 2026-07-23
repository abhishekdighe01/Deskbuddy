from flask import Flask, request, jsonify, Response
import requests
import tempfile
import os
import traceback
import wave
import json
import audioop
from multiprocessing import Process
from datetime import datetime
from vosk import Model, KaldiRecognizer

app = Flask(__name__)

RENDER_ASK_URL = "https://dessky.onrender.com/ask"
VOSK_MODEL_PATH = r"E:\PROJECTS\DESKKY requirements\DESKKY server\vosk-model-small-en-us-0.15"

print("Loading Vosk model...")
vosk_model = Model(VOSK_MODEL_PATH)
print("Laptop voice server ready.")

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
STARTUP_WAV = os.path.join(BASE_DIR, "deskbuddy_startup.wav")


def log(msg):
    now = datetime.now().strftime("%H:%M:%S")
    print(f"[{now}] {msg}", flush=True)


def get_wav_info(wav_path: str):
    with wave.open(wav_path, "rb") as wf:
        return {
            "channels": wf.getnchannels(),
            "sample_width": wf.getsampwidth(),
            "frame_rate": wf.getframerate(),
            "num_frames": wf.getnframes(),
            "comp_type": wf.getcomptype(),
            "duration_sec": round(wf.getnframes() / wf.getframerate(), 2) if wf.getframerate() else 0
        }


def convert_speech_to_text(wav_path: str) -> str:
    info = get_wav_info(wav_path)
    log(f"WAV INFO -> {info}")

    with wave.open(wav_path, "rb") as wf:
        recognizer = KaldiRecognizer(vosk_model, wf.getframerate())
        recognizer.SetWords(True)

        while True:
            data = wf.readframes(4000)
            if len(data) == 0:
                break
            recognizer.AcceptWaveform(data)

        final_result = json.loads(recognizer.FinalResult())
        text = final_result.get("text", "").strip()
        log(f"STT RESULT -> '{text}'")
        return text


def ask_render(question: str) -> str:
    log(f"AI REQUEST QUESTION -> {question}")

    try:
        response = requests.post(
            RENDER_ASK_URL,
            json={"question": question},
            timeout=8
        )

        log(f"AI RESPONSE STATUS -> {response.status_code}")

        if response.status_code != 200:
            return "Sorry, I could not connect to the AI server."

        data = response.json()
        answer = data.get("answer", "").strip()

        if not answer:
            answer = "Sorry, I did not get any answer."

        answer = answer[:220]
        log(f"AI FINAL ANSWER -> {answer}")
        return answer

    except Exception as e:
        log(f"AI REQUEST FAILED -> {e}")
        return "Sorry, I could not reach the AI service."


def pick_female_voice(engine):
    preferred = ["zira", "aria", "jenny", "female", "hazel", "susan", "heera"]
    voices = engine.getProperty("voices")
    for voice in voices:
        blob = f"{voice.name} {voice.id}".lower()
        for key in preferred:
            if key in blob:
                return voice.id
    if voices:
        return voices[0].id
    return None


def normalize_wav_for_esp32(src_path: str, dst_path: str, target_rate: int = 16000, gain: float = 2.0):
    with wave.open(src_path, "rb") as wf:
        nchannels = wf.getnchannels()
        sampwidth = wf.getsampwidth()
        framerate = wf.getframerate()
        frames = wf.readframes(wf.getnframes())

    if sampwidth != 2:
        frames = audioop.lin2lin(frames, sampwidth, 2)
        sampwidth = 2

    if nchannels == 2:
        frames = audioop.tomono(frames, 2, 0.5, 0.5)
        nchannels = 1

    if framerate != target_rate:
        frames, _ = audioop.ratecv(frames, 2, 1, framerate, target_rate, None)

    frames = audioop.mul(frames, 2, gain)

    with wave.open(dst_path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(target_rate)
        wf.writeframes(frames)


def tts_worker(text: str, raw_out_path: str):
    try:
        import pyttsx3
        engine = pyttsx3.init()
        engine.setProperty("rate", 155)
        engine.setProperty("volume", 1.0)

        voice_id = pick_female_voice(engine)
        if voice_id:
            engine.setProperty("voice", voice_id)

        engine.save_to_file(text, raw_out_path)
        engine.runAndWait()
    except Exception:
        pass


def generate_tts_wav(text: str, final_out_path: str):
    raw_tmp = final_out_path.replace(".wav", "_raw.wav")

    p = Process(target=tts_worker, args=(text, raw_tmp))
    p.start()
    p.join(9)

    if p.is_alive():
        log("TTS TIMEOUT -> terminated")
        p.terminate()
        p.join()

    if not os.path.exists(raw_tmp) or os.path.getsize(raw_tmp) < 100:
        raise RuntimeError("TTS did not generate a valid WAV")

    normalize_wav_for_esp32(raw_tmp, final_out_path, target_rate=16000, gain=2.0)

    try:
        os.remove(raw_tmp)
    except Exception:
        pass

    log(f"TTS WAV INFO -> {get_wav_info(final_out_path)}")
    log(f"TTS OUTPUT SIZE -> {os.path.getsize(final_out_path)} bytes")


def ensure_startup_wav():
    if os.path.exists(STARTUP_WAV) and os.path.getsize(STARTUP_WAV) > 100:
        return

    log("Creating startup greeting WAV")
    generate_tts_wav("Hello, I am Desk Buddy, your personal assistant.", STARTUP_WAV)


@app.route("/")
def home():
    log("GET / -> health check")
    return "Laptop voice server is running"


@app.route("/startup")
def startup():
    try:
        ensure_startup_wav()
        with open(STARTUP_WAV, "rb") as f:
            wav_bytes = f.read()

        log(f"STARTUP WAV SIZE -> {len(wav_bytes)} bytes")
        return Response(
            wav_bytes,
            mimetype="audio/wav",
            headers={"Content-Disposition": "inline; filename=startup.wav"}
        )
    except Exception as e:
        log(f"STARTUP ROUTE FAILED -> {e}")
        return "startup error", 500


@app.route("/detect_wake", methods=["POST"])
def detect_wake():
    input_path = None

    try:
        log("========== /detect_wake START ==========")

        if "audio" not in request.files:
            log("NO AUDIO FILE IN REQUEST")
            return jsonify({"wake": False, "transcript": ""}), 400

        audio_file = request.files["audio"]

        with tempfile.NamedTemporaryFile(delete=False, suffix=".wav") as f:
            input_path = f.name
            audio_file.save(input_path)

        log(f"SAVED INPUT WAV -> {input_path}")
        log(f"INPUT WAV SIZE -> {os.path.getsize(input_path)} bytes")

        transcript = convert_speech_to_text(input_path).lower().strip()
        t = transcript

        wake = (
            t == "oh" or
            " oh " in f" {t} " or
            t in ["o", "owe", "ho"]
        )

        log(f"WAKE TRANSCRIPT -> {transcript}")
        log(f"WAKE DETECTED -> {wake}")
        log("========== /detect_wake END ==========")

        return jsonify({
            "wake": wake,
            "transcript": transcript
        })

    except Exception:
        log("EXCEPTION IN /detect_wake")
        traceback.print_exc()
        return jsonify({
            "wake": False,
            "transcript": ""
        }), 500

    finally:
        try:
            if input_path and os.path.exists(input_path):
                os.remove(input_path)
                log(f"DELETED TEMP FILE -> {input_path}")
        except Exception as e:
            log(f"FAILED TO DELETE TEMP FILE -> {e}")


@app.route("/voice", methods=["POST"])
def voice():
    input_path = None
    output_path = None

    try:
        log("========== /voice START ==========")

        if "audio" not in request.files:
            log("NO AUDIO FILE IN /voice REQUEST")
            return "No audio uploaded", 400

        audio_file = request.files["audio"]

        with tempfile.NamedTemporaryFile(delete=False, suffix=".wav") as f:
            input_path = f.name
            audio_file.save(input_path)

        log(f"SAVED COMMAND WAV -> {input_path}")
        log(f"COMMAND WAV SIZE -> {os.path.getsize(input_path)} bytes")

        transcript = convert_speech_to_text(input_path)
        log(f"COMMAND TRANSCRIPT -> {transcript}")

        if not transcript:
            transcript = "hello"
            log("EMPTY TRANSCRIPT -> fallback question used: hello")

        answer = ask_render(transcript)

        with tempfile.NamedTemporaryFile(delete=False, suffix=".wav") as f:
            output_path = f.name

        generate_tts_wav(answer, output_path)

        with open(output_path, "rb") as f:
            wav_bytes = f.read()

        log(f"RETURN WAV SIZE -> {len(wav_bytes)} bytes")
        log("========== /voice END ==========")

        return Response(
            wav_bytes,
            mimetype="audio/wav",
            headers={"Content-Disposition": "inline; filename=reply.wav"}
        )

    except Exception:
        log("EXCEPTION IN /voice")
        traceback.print_exc()
        return "server error", 500

    finally:
        try:
            if input_path and os.path.exists(input_path):
                os.remove(input_path)
                log(f"DELETED TEMP INPUT -> {input_path}")
        except Exception as e:
            log(f"FAILED TO DELETE INPUT -> {e}")

        try:
            if output_path and os.path.exists(output_path):
                os.remove(output_path)
                log(f"DELETED TEMP OUTPUT -> {output_path}")
        except Exception as e:
            log(f"FAILED TO DELETE OUTPUT -> {e}")


if __name__ == "__main__":
    ensure_startup_wav()
    log("Starting Flask server on 0.0.0.0:5000")
    app.run(host="0.0.0.0", port=5000, threaded=True)