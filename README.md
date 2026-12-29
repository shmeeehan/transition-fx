# Transition FX

A one-knob DJ transition effect for Ableton Live (VST3, Mac and Windows).

| Control | What it does |
|---|---|
| **Transition** (0–100%) | Closes a low-pass filter and, from 15% up, brings in a 6-second reverb tail. At 0% the sound passes through unchanged. |
| **Keep Sub** | On: the filter stops at 120 Hz, so the sub stays put. Off: it closes to 30 Hz and the track sinks into the reverb. |

Double-click the knob to return to 0%.

## Get the plugin

1. Open the **Actions** tab and click the latest run with a green tick.
2. Under **Artifacts**, download the Mac or Windows version and unzip it. The Mac download has a second zip inside.
3. Move `Transition FX.vst3` to:
   - Mac: `/Library/Audio/Plug-Ins/VST3/`
   - Windows: `C:\Program Files\Common Files\VST3\`
4. In Live's plug-in settings, turn on **VST3 System Folders** and rescan.

The plugin is not signed by a registered developer, so a Mac may block it the first time.

## Change the sound

The settings are at the top of `src/TransitionEngine.h`: reverb length and level, filter range, and where the reverb starts.
Run `python3 tests/test_sound.py` afterwards to check for clicks, level jumps and lost sub. Every push also rebuilds the plugin.

## Licence

Built with [JUCE](https://juce.com), which is available under AGPLv3 or a commercial licence. This project uses it under the [AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html).
