# ESP32-S3 Voice Control

Wake-word + voice-command system using Espressif ESP-SR (WakeNet + MultiNet).
Say **"Hi Lexin"** to activate, then speak one of the registered commands to
control LEDs or relays over GPIO.

---

## Hardware

### Requirements

| Part | Notes |
|------|-------|
| ESP32-S3 devkit (8 MB flash) | e.g. ESP32-S3-DevKitC-1 |
| INMP441 I2S MEMS microphone | Mono, 3.3 V |
| LED(s) with 220 Ω resistors | Or 5 V relay module(s) |

### Wiring

#### INMP441 microphone

| INMP441 pin | ESP32-S3 pin |
|-------------|-------------|
| VDD | 3.3 V |
| GND | GND |
| L/R | GND (selects left/mono channel) |
| SCK | GPIO 42 |
| WS | GPIO 2 |
| SD | GPIO 41 |

#### Outputs

| Signal | GPIO | Description |
|--------|------|-------------|
| LED / load | 10 | Controlled by "turn on/off the light" |
| Listen LED | 11 | Lit while device is listening for a command |
| Relay 1 | 12 | Controlled by "turn on/off relay" |
| Relay 2 | 13 | Controlled by "turn everything on/off" |

> All GPIO numbers can be changed in [main/gpio_ctrl.h](main/gpio_ctrl.h) and
> [main/i2s_mic.h](main/i2s_mic.h).

---

## Voice commands

| Phrase | Action |
|--------|--------|
| "turn on the light" | GPIO 10 HIGH |
| "turn off the light" | GPIO 10 LOW |
| "turn on relay" | GPIO 12 HIGH |
| "turn off relay" | GPIO 12 LOW |
| "turn everything on" | GPIO 10, 12, 13 HIGH |
| "turn everything off" | GPIO 10, 12, 13 LOW |

Additional commands can be registered in [main/sr_engine.c](main/sr_engine.c)
using `esp_mn_commands_add()`.

---

## Project structure

```
├── CMakeLists.txt          # Root build: target=esp32s3, partition table
├── partitions.csv          # 8 MB layout with 5 MB model partition
└── main/
    ├── idf_component.yml   # Pulls in espressif/esp-sr via component manager
    ├── CMakeLists.txt
    ├── main.c              # app_main — wires modules together
    ├── gpio_ctrl.h/.c      # Pin definitions, GPIO init, command execution
    ├── i2s_mic.h/.c        # I2S init for INMP441
    ├── sr_engine.h/.c      # AFE + WakeNet + MultiNet init, command registration
    └── audio_tasks.h/.c    # FreeRTOS tasks: audio feed (core 1) + detect (core 0)
```

---

## Build & flash

```bash
# One-time: set target (already set in CMakeLists.txt, but idf.py needs it too)
idf.py set-target esp32s3

# Configure flash size to 8 MB
idf.py menuconfig
# → Serial flasher config → Flash size → 8 MB
# → Partition Table → Custom partition table CSV (partitions.csv)

# Build, flash, and monitor
idf.py build flash monitor
```

After the first successful build, `compile_commands.json` is generated and
VS Code IntelliSense will resolve all ESP-IDF headers automatically.

---

## How it works

```
INMP441
  │ I2S (16 kHz, 32-bit MSB, mono)
  ▼
audio_feed_task (core 1)
  │ 32-bit → 16-bit shift, feeds AFE ring buffer
  ▼
AFE — noise suppression + VAD + WakeNet
  │ WAKENET_DETECTED
  ▼
audio_detect_task (core 0)
  │ 5 s command window, MultiNet inference
  ▼
gpio_ctrl_execute()
  │
  ▼
GPIO 10 / 12 / 13
```
