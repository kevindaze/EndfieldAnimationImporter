# EndfieldAnimationImporter User Guide

[繁體中文](README.md) | English

## Launch the game

1. On Windows x64, extract the full package and open `EAI.Launcher.exe`.
2. Click **Browse…**, select `Endfield.exe`, and click **Launch Game**.
3. Enter a playable scene and press **Num0**. Click **Connect to Game** above the tabs.
4. Use either Endministrator as the controlled character and select a partner. EAI spawns partners who are outside the party.

Use the launcher sidebar to switch languages, reopen the appearance mod guide, or open the logs. Before launching, disable other first-person or camera mods. If you previously installed EML's DLL autostart, remove it through EML.

## Import FBX or VMD

1. Stop playback. In **Animation Import → Import Engine**, select EAI or Blender. The Blender option requires [Blender 4.2 or later](https://www.blender.org/download/). If EAI cannot find it, select the folder containing `blender.exe`.
2. Click **Import Controlled FBX / VMD** or **Import Partner FBX / VMD**. For a two-character motion, import each character separately. For VMD, select the motion file directly.
3. In **Module Settings → Calibration**, select the controlled and partner animations in their respective sections, then click **Play Animation** to preview them. If you have no controlled animation, select a **Controlled Preset Pose**.

A controlled animation is tied to the Endministrator selected during import. If a different character moves incorrectly, select that character and import again. If VMD foot IK looks off, try importing with Blender.

## Calibrate placement and motion

- Use the timeline slider or frame buttons to seek. The slider shows the current time and total duration on the right. To loop a section, open **Trim Animation**, mark the start and end, then enable **Loop Range**.
- Enable **Sync Controlled / Partner Animations** to operate both timelines together.
- In **Bone Settings**, click **Refresh All Bones** and expand **All Bone Parameters**. **Partner** appears above **Controlled Character Bones**. Adjust the character root to move or rotate the whole character. Drag the sliders or click their values to type a number. Offsets use centimeters and angles use degrees.
- Choose a **Support Mode** to pin one foot or knee. Use the character root's Y offset to adjust height. Stop and play again to reset the support point.

Press **Num0** or **Esc** to return to the game.

## Save a pair and assign a hotkey

1. After calibration, click **Save Paired Animation**.
2. Open **Interaction Presets**, assign a paired animation to a numpad slot from **1–9**, and click **Save Settings**.
3. Turn on **Num Lock** and return to the game. Press the slot key to play, press it again to stop, or press another assigned key to switch.

Use **Rename** or **Delete** under **Paired Animations**. Deleting a pair clears its hotkeys and keeps the source animations in the library. To support another partner with the same pair, switch characters, recalibrate, and click **Add Support for Current Partner**. After recalibrating a supported partner, click **Update Current Partner Parameters** (更新當前角色參數). Enable partner animation reuse to play with a partner who has no saved parameters.

### Save or share a clip

Play the animation, open **Trim Animation** below the timeline, and mark the start and end. The clip must be at least 0.2 seconds long. Click **Save Animation** to add it to your library. To share a file, use **Save Clip As** and load the JSON through **Animation Import → Import Partner JSON**.

## Use Free Camera

Connect to the game, then click **Enable Free Camera** in the **Free Camera** tab or close the panel and use the shortcut (default **F9**). Press the same shortcut or **Esc** to exit.

| Action | Control |
| --- | --- |
| Move | **WASD** |
| Rise / descend | **E / Q** |
| Look around | Hold and drag the right mouse button |
| Move faster | Hold **Shift** |
| Play an interaction preset | Number row or numpad **1–9** |

Click **Reset Camera Position** to return near the controlled character. Enable **Hide Game UI When Camera Starts** to hide the interface while using Free Camera.

## Install and adjust EFMI appearances

EAI bundles EFMI and the Ryu appearance for the male Endministrator. Start the game through the EAI launcher and switch to the male Endministrator to use it. Disable Ryu before using another appearance for that character.

1. Click **Open mod Folder** in the launcher. Extract each appearance into its own subfolder under `mod` and keep its INI, meshes, textures, and dependencies in their original structure.
2. Launch through EAI and switch to the matching character. To disable an appearance, close the game and rename its folder to `DISABLED_originalName`.
3. Open **External Model Adjustments** in the Num0 or web panel. Click **Rescan** after adding or removing appearances.
4. Expand the appearance and use **Mesh Transform** to adjust parts. Click **Reset Mesh (Including Matching LODs)** to reset a part. Preview sliders under **Clothing Settings** and click **Save Settings** to keep the changes. If a parameter does not apply live, press **F10** to reload EFMI.

### Adjust contact

Switch to the male Endministrator and enable Ryu or another EFMI appearance that supports contact. Enable one at a time. Contact settings are saved per paired animation and partner.

1. Select the paired animation and partner. Open **Module Settings → Attachment Settings**, choose a contact mode, and play the animation to preview it.
2. Use the XYZ sliders to adjust position and depth. Watch the green marker while dragging. Pelvic Contact also has a volume slider. Click **Reset Attachment Settings** to reset contact for the current appearance and partner.
3. For a new pair, click **Save Paired Animation**. For an existing pair, click **Add Support for Current Partner** or **Update Current Partner Parameters** (更新當前角色參數) to save.

## Spawn characters and apply breast physics

- **Spawn a character** from the **Spawn Character** tab. Select an operator and click **Spawn** to set them as the partner. Select and spawn another operator to replace them, or click **Remove Character**. If an operator is missing from the selector, check the whitelist and click **Save Whitelist**.
- **Apply breast physics** in the **Breast Physics** tab. Enable physics and select the controlled character, partner, or a character manually. If the tab reports a missing preset or skeleton, choose a supported character. Use one breast physics mod per character.

## Troubleshooting

| Symptom | What to do |
| --- | --- |
| Panel is missing or the game cannot connect | Extract the full package and restart through the EAI launcher. Press **Num0** in a playable scene and disable other camera mods. |
| FBX or VMD import fails | Stop playback. Use a single-character FBX or a VMD with character motion. Check the Blender path if using Blender. |
| Numpad shortcut does nothing | Check **Num Lock**, the assigned slot, and any character message in the panel. |
| A saved clip or paired source is missing | In **Animation Import**, load the saved JSON or the JSON referenced by the pair. |
| An appearance is visible in-game but missing from the list | Open **External Model Adjustments → Mod Scan** and click **Rescan**. |
| An appearance requires a newer EFMI version | Update EAI or use a compatible version of the appearance. |
| An appearance or adjustment does not apply | Check the `mod` subfolder, character, and dependencies. Rescan and save. Press **F10** if a reload is needed. |

When reporting an issue, use **Open Logs** in the launcher to collect `launch.log` and `host.log`. Include your EAI version, characters, and steps to reproduce. To back up settings and animations, click **Open Data Folder** in the launcher and copy the entire `Interaction` folder.

Breast skeleton and character presets reference [Secondary-bodyphysics](https://github.com/Sp1cHless/Arknights-Endfield-Plugin-Secondary-bodyphysics).
