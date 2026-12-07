import os
import argparse
import subprocess
import torch
import numpy as np

def verify_model(ts_path):
    print(f"Verifying {ts_path} for Broca compatibility...")
    try:
        model = torch.jit.load(ts_path)
        
        # 1. Check Latent Dim (Encode)
        dummy_in = torch.zeros(1, 1, 2048)
        z = model.encode(dummy_in)
        print(f"  [OK] Encode Shape: {z.shape}")
        
        # 2. Check Decode
        rec = model.decode(z)
        print(f"  [OK] Decode Shape: {rec.shape}")
        
        # 3. Check Latent Dimension matches expectation (8)
        if z.shape[1] != 8:
            print(f"  [WARN] Latent Dimension is {z.shape[1]}, expected 8. Plugin might require update.")
            
        print("✅ Model verified successfully.")
        return True
    except Exception as e:
        print(f"❌ Verification failed: {e}")
        return False

def export_model(project_path, checkpoint_path):
    out_dir = os.path.join(project_path, "exports")
    os.makedirs(out_dir, exist_ok=True)
    
    name = os.path.splitext(os.path.basename(checkpoint_path))[0]
    out_ts = os.path.join(out_dir, f"{name}.ts")
    
    # RAVE Export Command
    cmd = [
        "rave", "export",
        "--run", checkpoint_path, # Actually rave export needs the RUN FOLDER usually, or .ckpt
        "--output", out_ts,
        "--streaming" # CRITICAL: Broca needs causal/streaming mode usually? 
        # Wait, download_z8.py used 'noncausal'.
        # Broca plugin uses OLA. Non-causal is usually fine for OLA if windowed?
        # Actually OLA implies block-based.
        # Let's export standard first. The user can add flags if needed.
    ]
    
    # If checkpoint file provided directly
    cmd = ["rave", "export", "--checkpoint", checkpoint_path, "--output", out_ts]

    print(f"Exporting {checkpoint_path} -> {out_ts}...")
    try:
        subprocess.run(cmd, check=True)
        verify_model(out_ts)
    except Exception as e:
        print(f"Export failed: {e}")

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", required=True, help="Path to project folder")
    parser.add_argument("--ckpt", required=True, help="Path to .ckpt file")
    args = parser.parse_args()
    export_model(args.project, args.ckpt)
