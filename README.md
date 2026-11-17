# Band in a Box

**Band in a Box** is a Texas A&M University electronic systems engineering technology capstone project developing a portable, four-channel audio system. The intended system combines instrument and microphone inputs, per-channel digital audio effects, preset management, a touchscreen interface, and amplified speaker output in one unit.

> **Development status:** The repository contains an in-progress control-interface prototype. The graphical interface and its local configuration/preset storage can be exercised without the audio hardware. The DSP connection, real-time audio algorithms, and finished amplifier system are not yet implemented by this GUI.

## Project overview

The planned signal path includes analog inputs and their conditioning, audio conversion, dedicated DSP hardware, and output amplification. A **Raspberry Pi 5** is planned to run the user interface; the selected **Analog Devices EV-21569-SOM** is the intended platform for DSP development. Hardware gain and volume are separate from the digital controls in the GUI.

The software currently models four independently configurable channels. Each channel has a six-band EQ and effect settings. Users can save configurations for one channel or all four channels as presets.

## Repository contents

| Directory | Purpose |
| --- | --- |
| [`GUI_Software/`](GUI_Software/) | Qt Quick/QML touchscreen GUI and C++ configuration and preset backend. This is the runnable software prototype. |

Other project folders may contain hardware designs, DSP research, documentation, or experiments as development continues.

## Getting started with the GUI

1. Install **Qt Creator** and a **Qt 6.10 or newer** desktop kit with Qt Quick/Qt Quick Controls and CMake support.
2. Clone or download this repository.
3. In Qt Creator, open **`GUI_Software/CMakeLists.txt`** as a project.
4. Select an available desktop kit, allow CMake to configure, and build/run **`appGUI_Software`**.
5. Use the Home screen to open **Channels**, **Mixer**, or **Presets**.

For setup details, the screen-by-screen user guide, file layout, JSON storage, testing, and current limitations, see **[GUI Software README](GUI_Software/README.md)**.

## Current software features

- **Channels:** View four inputs and edit each channel's EQ and effects.
- **Mixer:** Four parallel channel strips with horizontal sliders and a shared vertical scroll area.
- **EQ:** Six fixed frequency bands (60, 150, 400, 1,000, 3,000, and 10,000 Hz), each adjustable from -12 to +12 dB in 0.5 dB increments.
- **Effects:** Reverb, Chorus, and Delay with enable switches and wet-mix adjustments. These are configuration controls, not yet functional DSP algorithms.
- **Presets:** Save, apply, edit, and delete individual channel presets and four-channel band presets. Band presets contain independent copies of each channel's settings.
- **Persistence:** The application saves presets and the active configuration as JSON in the platform's application-data directory.

## Important limitations

**Running the GUI does not process or output audio.** The C++ backend currently logs *DSP command previews* instead of transmitting commands to the SHARC hardware. Raspberry Pi deployment and the on-screen keyboard also require additional setup and testing. This repository documents work in progress rather than a completed audio product.
