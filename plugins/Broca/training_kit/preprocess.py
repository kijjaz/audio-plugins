import os
import argparse
import librosa
import soundfile as sf
from tqdm import tqdm
import numpy as np

def preprocess_dataset(project_path):
    raw_dir = os.path.join(project_path, "dataset_raw")
    out_dir = os.path.join(project_path, "dataset_ready")
    
    if not os.path.exists(raw_dir):
        print(f"Error: {raw_dir} does not exist.")
        return

    files = []
    for root, _, filenames in os.walk(raw_dir):
        for f in filenames:
            if f.lower().endswith(('.wav', '.mp3', '.flac', '.aiff', '.ogg')):
                files.append(os.path.join(root, f))
    
    print(f"Found {len(files)} audio files.")
    
    target_sr = 44100
    
    for fpath in tqdm(files):
        try:
            # Load and Resample to 44.1k, Force Mono
            y, sr = librosa.load(fpath, sr=target_sr, mono=True)
            
            # Peak Normalize to -1.0 dB
            peak = np.max(np.abs(y))
            if peak > 0:
                y = y / peak * 0.89 # Approx -1dB
            
            # Save to output
            # Retain filename, flatten structure
            # (Simplification: flat structure avoids deep nesting issues)
            base_name = os.path.splitext(os.path.basename(fpath))[0]
            out_name = f"{base_name}_broca.wav"
            out_path = os.path.join(out_dir, out_name)
            
            sf.write(out_path, y, target_sr)
            
        except Exception as e:
            print(f"Failed to process {fpath}: {e}")

    print("Preprocessing Complete.")

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", required=True, help="Path to project folder")
    args = parser.parse_args()
    preprocess_dataset(args.project)
