# Broca v0.1.0 — Custom Voice Profile Kit (`.broca`)

Create custom speaker and articulatory profiles (`.broca`) for the **Broca** VST3/AU/Standalone plugin in seconds—with **zero GPU or LibTorch dependencies**.

## Prerequisites

```bash
pip install -r requirements.txt
```
*(Even with standard Python + `numpy` alone, `.wav` files are supported out of the box.)*

## Fit a `.broca` Profile from Vocal Recordings

1. Place 10 seconds to 10 minutes of clean, dry vocal or speech `.wav` / `.flac` / `.aiff` files into a folder (e.g., `./my_voice_samples/`).
2. Run the profile fitter:
   ```bash
   python3 fit_broca_profile.py \
     --input_dir ./my_voice_samples \
     --name "Studio Narrator" \
     --output ./StudioNarrator.broca
   ```
3. Open **Broca** in your DAW, click **`LOAD`** in the top header bar, and select `StudioNarrator.broca`.
4. You can also tweak any factory voice inside the plugin and click **`SAVE`** to export a `.broca` JSON file for manual editing or sharing.
