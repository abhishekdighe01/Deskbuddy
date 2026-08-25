DeskBuddy 🤖

An AI-powered desktop companion that combines conversational AI, speech recognition, text-to-speech, ESP32 hardware, Wi-Fi communication, and an animated OLED interface.
DeskBuddy is a prototype physical AI assistant designed to make interaction with an AI system more natural and engaging. Instead of limiting the assistant to a terminal or browser, the project combines software and embedded hardware to create a small interactive desktop companion.
The system supports voice-based interaction, AI question/answer processing, speech output, and an ESP32-driven OLED face that provides visual feedback such as idle and thinking states.

✨ Features
🎙️ Voice interaction using speech-to-text
🧠 AI-powered question answering through an HTTP API
🔊 Text-to-speech response generation
👂 Vosk offline speech-recognition prototype
🗣️ SpeechRecognition-based voice interface
👀 Animated OLED face
💭 Thinking/idle visual states
😉 Automatic eye blinking
📡 ESP32 Wi-Fi communication
🌐 REST-style HTTP communication
🔌 Serial communication between PC and ESP32
🖥️ Flask-based voice-processing server
🔊 WAV audio generation and normalization
🚗 Experimental ESP32 motor-control module
🧩 Modular architecture allowing different voice-processing approaches
🏗️ System Architecture

DeskBuddy consists of several cooperating layers:

                        ┌──────────────────────┐
                        │        USER          │
                        │   Voice / Question   │
                        └──────────┬───────────┘
                                   │
                                   ▼
                    ┌─────────────────────────────┐
                    │       Voice Interface       │
                    │ SpeechRecognition / Vosk   │
                    └──────────────┬──────────────┘
                                   │
                                   ▼
                    ┌─────────────────────────────┐
                    │        Python Server        │
                    │          Flask API          │
                    └──────────────┬──────────────┘
                                   │
                                   ▼
                    ┌─────────────────────────────┐
                    │       AI Backend/API        │
                    │       /ask endpoint         │
                    └──────────────┬──────────────┘
                                   │
                         AI-generated answer
                                   │
                    ┌──────────────┴──────────────┐
                    │                             │
                    ▼                             ▼
          ┌──────────────────┐          ┌──────────────────┐
          │ Text-to-Speech   │          │ ESP32 Interface  │
          │    pyttsx3       │          │ Wi-Fi + OLED     │
          └────────┬─────────┘          └────────┬─────────┘
                   │                             │
                   ▼                             ▼
             WAV Audio                     Animated Face

🔄 How DeskBuddy Works

Voice interaction pipeline

Microphone
    │
    ▼
Speech Recognition
    │
    ├── SpeechRecognition
    │
    └── Vosk
    │
    ▼
Recognized Text
    │
    ▼
AI Backend (/ask)
    │
    ▼
AI Generated Answer
    │
    ├──────────────► OLED / ESP32 state
    │
    ▼
Text-to-Speech
    │
    ▼
WAV Audio Response

The repository contains more than one voice-processing implementation because the project evolved through multiple prototypes.

🧠 AI Backend

DeskBuddy communicates with an external AI backend through an HTTP API.
The ESP32 implementation sends a request containing the user's question:
{
  "question": "What is artificial intelligence?"
}
The backend returns an answer in JSON form:
{
  "answer": "Artificial intelligence is..."
}

The ESP32 extracts the answer field and uses it as the assistant response.
The project currently references the backend endpoint:
https://dessky.onrender.com/ask
Note: The backend service is treated as an external dependency. The repository contains the client-side integration, but the exact AI model/provider behind the hosted endpoint may be changed independently.
🎙️ Speech Recognition
DeskBuddy contains two speech-recognition approaches.
1. SpeechRecognition-based prototype
The voice client uses Python's speech_recognition library to capture microphone input and convert speech to text.
The resulting text can then be sent to the ESP32 through serial communication.
Microphone
   ↓
SpeechRecognition
   ↓
Text
   ↓
Serial
   ↓
ESP32

2. Vosk-based speech recognition
The project also contains a Flask voice server using:
Vosk
Model
KaldiRecognizer
A local Vosk model is included/configured as:
vosk-model-small-en-us-0.15
This provides an alternative speech-to-text pipeline that does not depend on Google Speech Recognition for the recognition step.
Audio
   ↓
Vosk Model
   ↓
KaldiRecognizer
   ↓
Transcript

👂 Wake-Word Detection
The Flask voice server provides a:
POST /detect_wake
endpoint.
The current implementation performs prototype wake-word detection by checking the speech-recognition transcript for expected wake-word variations.
Example response:

{
  "wake": true,
  "transcript": "oh"
}

This should be considered a prototype wake-word mechanism, rather than a dedicated neural wake-word detection system.

🔊 Text-to-Speech
DeskBuddy uses:
pyttsx3
to convert AI-generated text into speech.
The generated audio is processed into a consistent WAV format suitable for the voice pipeline.
The processing targets:
Sample rate- 16 kHz
Channels- Mono
Sample width- 16-bit
Format-WAV

The system also contains a startup greeting audio mechanism for the assistant.
🤖 ESP32 Interactive Interface
The ESP32 acts as the embedded interface for DeskBuddy.
The ESP32 handles:
1. Wi-Fi connection
2. HTTP communication
3. AI API requests
4. OLED rendering
5. Face animation
6. Interaction states
7. Serial debugging

The ESP32 connects to the configured Wi-Fi network and communicates with the AI backend using HTTP/HTTPS.

👀 OLED Animated Face
DeskBuddy uses an OLED display with the U8g2 graphics library.
The project targets an:
SH1106 128 × 64 OLED
The display provides a simple animated robotic face.
Supported visual states
Idle
The assistant displays a neutral face.

  ◉       ◉

     ───

Thinking
The eyes and facial elements change to indicate that DeskBuddy is processing a request.

Blinking
The eyes periodically close and reopen to make the physical assistant feel more alive.

Conceptually:
Open
 ↓
Wait
 ↓
Close
 ↓
Short delay
 ↓
Open

This visual layer is one of the key differences between DeskBuddy and a conventional software-only chatbot.

📡 Communication
DeskBuddy uses multiple communication mechanisms depending on the component.

Wi-Fi
ESP32 connects to a wireless network and communicates with the backend.

ESP32
  │
  │ Wi-Fi
  ▼
Internet / Backend

HTTP/HTTPS
The ESP32 sends JSON requests to the AI backend.

Serial
The Python voice client can communicate with the ESP32 through a serial COM port.

Python
  │
  │ Serial
  ▼
ESP32

🖥️ Flask Voice Server
The project contains a Python Flask server that acts as a local voice-processing layer.

The main pipeline is:
Audio
  ↓
Speech-to-Text
  ↓
Wake Detection / Command Processing
  ↓
AI Backend
  ↓
AI Answer
  ↓
Text-to-Speech
  ↓
WAV Response

Complete voice processing pipeline

📁 Project Structure

The repository contains multiple development stages and experimental components. The exact structure may evolve, but the major components are organized around the following responsibilities:

DeskBuddy/
│
├── DESKKY requirements/
│   │
│   ├── DESKKY server/
│   │   ├── Vosk model
│   │   ├── Flask voice server
│   │   ├── Audio processing
│   │   └── Startup audio
│   │
│   └── ESP 32 CODE/
│       ├── ESP32 sketches
│       └── Hardware experiments
│
├── DESSKY/
│   └── DESSKY/
│       └── Project/client implementation
│
└── README.md

Some folders represent earlier prototypes or experimental implementations. For production use, these can be consolidated into a cleaner server/, esp32/, voice/, models/, and docs/ structure.

💻 Installation

Prerequisites

Install:
Python 3.x
Git
Arduino IDE
ESP32 board support for Arduino IDE
USB drivers required by your ESP32 board
For the Python components, install the required packages listed in the project's requirements files.

Example:
pip install -r requirements.txt
Depending on the selected voice implementation, packages may include:
flask
vosk
requests
pyttsx3
SpeechRecognition
PyAudio

Package names and versions should be taken from the corresponding project requirements file when setting up a specific development environment.

⚙️ Configuration
Wi-Fi configuration
Before flashing the ESP32, configure your Wi-Fi credentials in the firmware.
Use placeholders rather than committing real credentials:
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
Never commit real Wi-Fi passwords, API keys, tokens, or other secrets to GitHub.
For a cleaner implementation, move secrets into a local configuration file that is excluded through .gitignore.

🎙️ Vosk Model Configuration
The Vosk server requires the speech-recognition model to be available locally.
Recommended configuration:
import os
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
VOSK_MODEL_PATH = os.path.join(
    BASE_DIR,
    "vosk-model-small-en-us-0.15"
)

This makes the application portable between computers instead of depending on an absolute Windows path.

▶️ Running the Voice Server
Start the Flask voice server using the project's Python server file.

Example:
python laptop_voice_server.py
Once started, the server exposes the configured Flask endpoints locally.
You can verify the server using:
GET /
🔌 Flashing the ESP32
Open the appropriate .ino sketch in Arduino IDE.
Install ESP32 board support.
Install the required libraries.
Select the correct ESP32 board.
Select the correct COM port.
Configure Wi-Fi credentials.
Configure the backend URL.
Upload the firmware.
Open Serial Monitor to verify the connection.

The ESP32 should:
Boot
 ↓
Initialize OLED
 ↓
Connect to Wi-Fi
 ↓
Enter idle state
 ↓
Process requests
 ↓
Display interaction state

🧪 Experimental Hardware Module

The repository also contains ESP32 motor-control experiments using:

Digital motor-control pins
PWM
Motor driver inputs
Forward movement
Reverse movement
Stop control
The motor-control sketches represent an experimental hardware/mobility module and are not necessarily part of the primary DeskBuddy conversational pipeline.

🔐 Security Considerations
Before making the repository public, make sure that:
Wi-Fi passwords are removed
API keys are removed
Access tokens are removed
Private URLs are reviewed
.env files are ignored
Local machine paths are removed
Credentials are replaced with environment/configuration variables

Recommended .gitignore entries:
# Python
__pycache__/
*.py[cod]

# Virtual environments
.venv/
venv/
env/

# Environment / secrets
.env
.env.*
secrets.h
secrets.cpp

# IDE
.vscode/
.idea/

# OS
.DS_Store
Thumbs.db

# Logs
*.log

# Generated audio
*.wav

# Temporary files
*.tmp
*.temp

🚧 Current Limitations
DeskBuddy is a prototype and currently has several areas that can be improved:
Wake-word detection is currently based on transcript matching.
Voice processing has multiple prototype implementations.
The AI backend is an external dependency.
The ESP32 has limited processing resources for local AI workloads.
Some configuration is still environment-specific.
The repository contains experimental/legacy hardware sketches.
The Vosk model increases repository size.
The current architecture can be simplified and modularized further.

🚀 Future Improvements
Potential improvements include:
AI
Integrate a dedicated LLM backend
Add conversational memory
Add Retrieval-Augmented Generation (RAG)
Add tool/function calling
Add local LLM support
Add context-aware responses
Voice
Dedicated neural wake-word detection
Better noise cancellation
Voice activity detection
Speaker identification
Fully offline voice pipeline
Improved TTS voices
Robotics
Servo-controlled head movement
Head tracking
Eye movement based on speech
Physical gestures
Object/person detection
Autonomous navigation
Embedded
Better ESP32 power management
OTA firmware updates
Improved Wi-Fi recovery
Secure API authentication
MQTT/WebSocket communication
User Experience
More OLED expressions
Emotion/state visualization
Voice activity animations
Customizable personality
Desktop companion application

🎯 Project Goals

The long-term goal of DeskBuddy is to evolve from a simple voice assistant into a physical AI companion capable of:

Understand
    ↓
Reason
    ↓
Respond
    ↓
Speak
    ↓
Express
    ↓
Interact physically
The combination of conversational AI, embedded systems, voice interfaces, and human-friendly visual feedback provides the foundation for that goal.

📌 Development Status
Status: 🚧 Prototype / Active Development

The project contains several experimental implementations developed while exploring:
AI assistants
Speech recognition
Embedded systems
ESP32 communication
OLED animation
Text-to-speech
Voice APIs
Physical AI interfaces
The architecture is expected to evolve as these components are consolidated.

👨‍💻 Author
Abhishek Dighe
AI/ML Engineering Student
Interested in:
Artificial Intelligence
Machine Learning
Computer Vision
Robotics
Generative AI
Embedded AI
Physical AI

⭐ Acknowledgement

DeskBuddy combines concepts and technologies from speech processing, embedded systems, web APIs, conversational AI, and human-computer interaction to explore the development of an accessible physical AI assistant.
