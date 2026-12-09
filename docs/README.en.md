# EndfieldAnimationImporter User Guide

[繁體中文](README.md) | English | [日本語](README.ja.md)

## Launch the game

1. On Windows x64, extract the full package and open `EAI.Launcher.exe`.
2. Click **Browse…**, select `Endfield.exe`, and click **Launch Game**.
3. Enter a playable scene and press **Num0** to open the EAI panel. Click **Connect to Game** above the tabs.
4. Use either Endministrator as the controlled character and select a partner from **Partner**. Partners outside the party are spawned automatically.

Use the **−** and **+** buttons beside bone, external model and attachment offset sliders to adjust by 0.1. Integer-only outfit options move one step per click.

Use the launcher sidebar to switch languages, reopen the appearance mod guide, or open the log and data folders. Before launching, disable other first-person or camera mods; if you previously installed EML's DLL autostart, remove it through EML first.

## Import FBX or VMD

1. Stop playback. In **Animation Import → Import Engine**, select EAI or Blender. The Blender option requires [Blender 4.2 or later](https://www.blender.org/download/). If EAI cannot find it, select the folder containing `blender.exe`.
2. Click **Import Controlled FBX / VMD** or **Import Partner FBX / VMD**. For a two-character motion, import each character separately. For VMD, select the motion file directly.
3. In **Settings → Calibration**, select the controlled and partner animations in their respective sections, then click **Play Animation** to preview them. If you have no controlled animation, select a **Controlled Preset Pose**.

A controlled animation is tied to the Endministrator selected during import. If a different character moves incorrectly, select that character and import again. If VMD foot IK looks off, reimport with Blender.

## Calibrate placement and motion

- Use the timeline slider, **Previous Frame**, or **Next Frame** to seek. The slider shows the current time and total duration on the right. To loop a section, open **Trim Animation**, mark the start and end, then enable **Loop Range**.
- Enable **Sync Controlled / Partner Animations** to operate both timelines together.
- In **Bone Settings**, click **Refresh All Bones** and expand **All Bone Parameters**. **Partner** appears above **Controlled Character Bones**. Adjust the character root to move or rotate the whole character. Drag sliders or click their values on the right to type exact numbers. Offsets use centimeters and angles use degrees.
- Choose a **Support Mode** to pin one foot or knee. Use the character root's Y offset to adjust height. Stop and play again to reset the support point.

Press **Num0** or **Esc** to return to the game.

## Save a pair and assign a hotkey

1. After calibration, click **Save Paired Animation**.
2. Open **Interaction Presets**, assign a paired animation to a numpad slot from **1–9**, and click **Save Settings** (**Save Hotkeys and Slots** in the web panel).
3. Turn on **Num Lock** and return to the game. Press the slot key to play, press it again to stop, or press another assigned key to switch.

Use **Rename** or **Delete** under **Paired Animations**. Deleting a pair clears its hotkeys and keeps the source animations in the library. To support another partner with the same pair, switch characters, recalibrate, and click **Add Support for Current Partner**. After recalibrating a supported partner, click **Update Current Partner Parameters**. Enable **Enable Cross-Character Animation Reuse** to play with a partner who has no saved parameters.

### Share all paired animations

In the Num0 panel, open **Module Settings → Calibration → Paired Animations**, select **Export All Paired Animations**, and share the ZIP. The recipient selects **Import Paired Animations** and opens the ZIP directly. Pairs, character-specific calibration, and referenced clips are appended to the library. Existing pairs and hotkeys are preserved. Assign hotkeys to the imported pairs. Install any EFMI appearances used by the pair separately.

### Play multiple pairs in one scene

Assign paired animations to numpad slots, then turn on **Group Scene Mode** at the bottom of **Module Settings**. Choose a partner, return to the game, stand where you want the pair to appear, and press **Num 1–9**. Move or choose another partner before spawning the next pair. Earlier pairs keep playing.

Use **Remove Last Pair** to remove pairs in reverse order. Turning off Group Scene Mode clears the generated pairs.

### Save or share a clip

Play the animation, open **Trim Animation** below the timeline, and mark the start and end. The clip must be at least 0.2 seconds long. Click **Save Animation** to add it to your library. To share a file, use **Save Clip As** and load the JSON through **Animation Import → Import Partner JSON**.

## Install and adjust EFMI appearances

EAI bundles EFMI and the Ryu appearance for the male Endministrator. Start the game through the EAI launcher and switch to the male Endministrator to use it. Disable Ryu before using another appearance for that character.

1. Click **Open mod Folder** in the launcher. Extract each appearance into its own subfolder under `mod` and keep its INI, meshes, textures, and dependencies in their original structure.
2. Launch through EAI and switch to the matching character. To disable an appearance, close the game and rename its folder to `DISABLED_originalName`.
3. Open **External Models** (**External Model Adjustments** in the web panel). Click **Rescan** after adding or removing appearances.
4. Expand the appearance and use **Mesh Transform** to adjust parts, or click **Reset Mesh (Including Matching LODs)** to reset a part. Preview sliders under **Clothing Settings** and click **Save Settings** to keep the changes. If a parameter does not apply live, press **F10** to reload EFMI.

If outfit hotkeys conflict with game controls, select **Disable appearance mod hotkeys** under **External Model Adjustments** and use the **Clothing Settings** sliders to change outfits. Clear the checkbox to restore the hotkeys.

### Adjust contact

Switch to the male Endministrator and enable Ryu or another EFMI appearance that supports contact. Enable one at a time. Contact settings are saved per paired animation and partner.

1. Select the paired animation and partner. Open **Settings → Attachment Settings**, choose a contact mode, and play the animation to preview it.
2. Use the XYZ sliders to adjust position and depth while watching the green marker. Click **Reset Attachment Settings** to reset contact for the current appearance and partner only.
3. For a new pair, click **Save Paired Animation**. For an existing pair, click **Add Support for Current Partner** or **Update Current Partner Parameters** to save.

## Expression settings

Under **Expression Settings**, choose a **Climax Preset** and enable **Interaction Climax Auto-Link**. Play a paired animation with **Mouth Contact** or **Pelvic Contact** enabled. The expression advances through its stages as insertion builds progress. To inspect one stage, turn off auto-link and choose a **Preview Stage**.

Open **Basic Expressions** to adjust the eyes, mouth, or blush manually. Turn off **Mouth Contact** when previewing a mouth shape.

### Edit and save an expression

1. Press **Num0** and expand **Expression Settings → Expression Tuning Studio**. Choose the expression and stage under **Edit Slot**, then enable **Live Studio Preview**.
2. Drag a slider or click its number to enter a value. To adjust eye or mouth limits for just the current character, open **Global & Character Limits** and enable **Character Override On**.
3. Click **Save Studio JSON** to keep your changes for the next launch. Turn off live preview to return to animation playback.

To restore the current stage, click **Reset Slot to Default**, then **Save Studio JSON**. To back up the entire studio, click **Save Studio JSON As**.

## Sound and playback speed

Open **Sound Settings** to adjust impact, oral wet, and climax SFX volumes and choose a voice for all pairs. Select **Off** to keep only the contact and climax sound effects.

During playback, press ↑ or ↓ to change speed by 0.1× (0.5–2×). The gauge shows the current speed on its right. Faster playback builds progress faster. Raise **Climax threshold** under **Expression Settings** to take longer to reach climax.

## Use Free Camera

Connect to the game, then click **Enable Free Camera** in the **Free Camera** tab or close the panel and press the shortcut (default **F9**). Press the same shortcut or **Esc** to exit.

| Action | Control |
| --- | --- |
| Move | **WASD** |
| Rise / descend | **E / Q** |
| Look around | Hold and drag the right mouse button |
| Move faster | Hold **Shift** |
| Play an interaction preset | Number row or numpad **1–9** |

Click **Reset Camera Position** to return near the controlled character. Enable **Hide Game UI When Camera Starts** to hide the interface while using Free Camera.

## VR Mode and Controls

Supports all OpenXR-compatible headsets (Meta Quest 3 / 3S / 2 / Pro, PICO 4 / Ultra, Valve Index, etc.). When VR Launch Mode is unchecked, normal desktop gameplay stays completely isolated.

1. Connect your headset via Virtual Desktop (VDXR), Meta Quest Link, PICO Connect, or SteamVR, and set it as the active system OpenXR runtime.
2. Enable **VR Launch Mode** in `EAI.Launcher.exe`, then click **Launch Game**.
3. Enter a playable scene and wait for loading to finish, then press **F8** (or click **Start VR Stream** in the panel) to enter True Same-Frame Dual-Eye Stereo VR.

| Action | Controller / Key |
| --- | --- |
| Move along gaze direction (including vertical) | **Left Thumbstick** |
| Turn view (default 30° snap turn) | **Right Thumbstick** |
| Grab and reposition the 3D world | Hold **Right Grip** and drag |
| Recenter view and reset offset | **Left Thumbstick Click** or **F7** |
| Toggle game UI visibility | **Left Grip** |
| Toggle floating VR EAI panel | **Right A Button** |
| Point and click floating panel | **Left / Right Trigger** |
| Start / stop VR streaming | **F8** |

You can fine-tune **World Scale**, **IPD Scale**, **VR Render Scale**, **RCAS Sharpen**, and **VR View Mode** (Free View / First Person / Follow Camera) in the VR panel.

## Breast physics and spawning characters

- **Breast Physics** — Open **Breast Physics**, enable **Enable Partner Breast Physics**, and choose **Auto-Apply to Partner**, **Auto-Apply to Controlled Character**, or select an operator manually. During a side-lying animation, the breasts shift toward the ground as the torso tilts. Pause to inspect the pose. They return to their resting position when the character straightens. If the tab reports a missing preset or skeleton, switch to a supported character. Use only one breast physics mod per character.
- **Spawn Character** — Open **Spawn** (**Spawn Character** in the web panel), choose an operator, and click **Spawn** to set them as the partner. Spawn another operator to replace them, or click **Remove Character**. If an operator is missing from the selector, enable them under **Spawn Character Whitelist** and click **Save Whitelist**.

## Troubleshooting

| Symptom | What to do |
| --- | --- |
| Panel is missing or the game cannot connect | Extract the full package and restart through the EAI launcher. Press **Num0** in a playable scene and disable other camera mods. |
| FBX or VMD import fails | Stop playback. Use a single-character FBX or a VMD with character motion. Check the Blender path if using Blender. |
| Numpad shortcut does nothing | Check **Num Lock**, the assigned slot, and any character message in the panel. |
| A saved clip or paired source is missing | In **Animation Import**, load the saved JSON or the JSON referenced by the pair. |
| An appearance is visible in-game but missing from the list | Open **External Models → Mod Scan** and click **Rescan**. |
| An appearance requires a newer EFMI version | Update EAI or use a compatible version of the appearance. |
| An appearance or adjustment does not apply | Check the `mod` subfolder, character, and dependencies. Rescan and save. Press **F10** if a reload is needed. |
| Expression progress bar does not advance | Confirm **Interaction Climax Auto-Link** is checked and the animation is playing; when mouth or pelvic contact is active, adjust attachment offsets so contact enters range. |
| VR headset does not connect or shows no image | Verify **VR Launch Mode** is checked in the launcher, the headset is connected with your streaming app set as the active OpenXR runtime, and press **F8** after the scene finishes loading. |

When reporting an issue, use **Open Logs** in the launcher to collect `launch.log` and `host.log`, and include your EAI version, characters, and steps to reproduce. To back up settings and animations, click **Open Data Folder** in the launcher and copy the entire `Endfield` folder (located at `%LOCALAPPDATA%\AnimationImporter\Endfield`).

Breast skeleton and character presets reference [Secondary-bodyphysics](https://github.com/Sp1cHless/Arknights-Endfield-Plugin-Secondary-bodyphysics).
