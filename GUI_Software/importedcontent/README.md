# Band in a Box: Mixer screen (four-channel scrollable EQ + effects)

This is an **incremental patch** for the existing `GUI_Software/` project, assuming the prior *Presets Screen* and *Band Preset Selection/Delete* updates were installed. It does not include or replace your existing saved JSON files.

## Files to merge

Copy these files into `~/Documents/Band-In-A-Box/GUI_Software/`, preserving the indicated folders:

| Patch file | Action |
|---|---|
| `MixerPage.qml` | **New** |
| `Main.qml` | Replace latest file (adds Mixer routing, preserves preset and channel routes) |
| `CMakeLists.txt` | Replace or merge **only** the new `MixerPage.qml` QML_FILES entry if you have customized CMake |
| `backend/AppController.h` | Replace latest version; adds `mixerEffects` read-only QML property |
| `backend/AppController.cpp` | Replace latest version; implements `mixerEffects()` while retaining all existing handlers |

Do **not** replace `ChannelConfig.h`, `ConfigManager.*`, `PresetManager.*`, `ChannelDetail.qml`, `ChannelsPage.qml`, `HomePage.qml`, `BandPresetDetail.qml`, `PresetsPage.qml`, or `main.cpp`.

If you changed any of the five existing files yourself since installing the previous patch, merge these changes instead of overwriting the newer local work.

## Features

- A physical mixer-inspired layout with four parallel strips and consistent channel colors.
- Global **band preset selector + Apply**. Choosing in the dropdown alone does not load it.
- **Save As** dialog creates a new band preset from all four live channels.
- Each channel has its own **channel preset selector + Apply** and active preset status.
- One synchronized vertical `ScrollView` under **fixed channel headers**.
- **All / EQ / Effects** section filters.
- Six EQ sliders per channel (`60, 150, 400, 1000, 3000, 10000 Hz`), `-12` to `+12 dB` with `0.5 dB` steps, enable toggle, and Flat EQ button.
- One wet-mix slider (0–100%) and an enable switch for each current effect: Reverb, Chorus, Delay. Values convert to normalized `0.0–1.0` for C++.
- Sliders update the **live configuration** through existing `AppController` methods, so Channel Detail and Mixer share the same data.
- No extra digital gain or volume controls.
- Controls use Qt Quick Controls **Basic** style on the new screen only, to avoid native-style customization conflicts.

## Effect scalability

`MixerPage.qml` does **not** hard-code the three effect names or the number of effects. It renders a `Repeater` over `appController.mixerEffects`, where each descriptor currently has `key`, `label`, and `controlLabel`. The config for each effect is read via `channel[effect.key]`.

For a future effect such as distortion, the Mixer UI itself does not need editing, **but the backend and other screens do**:

1. Add the effect's data to `ChannelConfig.h` and expose it in the channel map in `AppController.cpp` (`channelToMap`).
2. Teach `ConfigManager.cpp` and draft editing in `AppController.cpp` how to read and update that effect.
3. Extend JSON serialization/deserialization in `PresetManager.cpp` and `ConfigManager.cpp` so active sessions and saved presets persist it. Preserve loading of older JSON lacking the new effect field.
4. Add a descriptor to `AppController::mixerEffects()`.
5. Update the Channel Detail and saved-preset editor to support the newly added effect. These earlier screens still have their own effect layouts.

The current mixer's effect sliders control only **Wet Mix** and enabled state. Additional parameters (delay time, feedback, decay, chorus rate/depth, etc.) need DSP definitions and their own backend setter/model before becoming real controls.

## Build and test in Qt Creator

1. **Back up** the working project before merging.
2. Extract the archive, merge the files listed above, and open `GUI_Software/CMakeLists.txt` in Qt Creator.
3. Reconfigure CMake, rebuild `appGUI_Software`, and navigate Home → Mixer.
4. Change CH1 60 Hz by +0.5 dB. Navigate to Channels → CH1 and confirm the same value appears. Return to Mixer.
5. Toggle CH2 Reverb and adjust its Wet Mix to 25%. Confirm it appears in CH2's Effects detail and survives restarting the app.
6. Choose a saved channel preset in CH3. Confirm nothing changes until you press CH3 **Apply**.
7. Choose a band preset. Confirm nothing changes until you press the global **Apply**; then verify all four channel settings update.
8. Choose **Save As...**, name a new band preset, and confirm it appears under Presets and can be loaded later.
9. Test touch scrolling **outside** the slider tracks. Horizontal slider drag adjusts; scrolling on the surrounding panel moves the entire mixer.

## Limitations

- This is a **GUI/backend integration patch**, not a working SHARC DSP firmware implementation. The existing backend logs DSP command previews, but does not transmit to hardware.
- Each slider change currently calls the existing setter, which saves `active_session.json`; a later production optimization should debounce/throttle persistence to limit disk writes during extended dragging.
- Virtual keyboard behavior on the Pi needs its separate Qt Virtual Keyboard configuration.
- **Qt compilation was not available** in the generation environment. Check the project with your installed macOS Qt Creator kit before deploying.
