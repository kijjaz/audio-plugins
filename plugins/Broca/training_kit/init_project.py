import os
import yaml
import argparse

def init_project(project_name):
    """
    Scaffolds a new Broca Training Project.
    """
    root = os.path.join(os.getcwd(), project_name)
    
    dirs = [
        "dataset_raw",    # Drop original files here
        "dataset_ready",  # Preprocessed files go here
        "checkpoints",    # Training outputs
        "exports"         # Final .ts files
    ]
    
    print(f"Creating project: {project_name}")
    for d in dirs:
        path = os.path.join(root, d)
        os.makedirs(path, exist_ok=True)
        print(f"  + {path}/")

    # Standard Broca Config (YAML)
    # Based on RAVE v2 configurations
    config = {
        "model_type": "rave",
        "data": {
            "dataset": "dataset_ready",
            "sampling_rate": 44100,
            "target_audio_len": 4096, # Chunk size for training
            "batch_size": 8
        },
        "preprocess": {
            "sr": 44100,
            "channels": 1 # Broca is Mono-Internal
        },
        "rave": {
            "latent_size": 8, # Standard Broca Latent Dimension
            "encoder": {
                "capacity": 64,
                "ratios": [4, 4, 4, 2] # 4*4*4*2 = 128x downsampling? No, need 2048/x?
                # Wait, block size 2048. Latent update rate?
                # RAVE standard is usually ratios giving ~43Hz or similar.
                # If we want 44100Hz -> Latent.
                # Let's stick to RAVE defaults or specific "Broca" ratios.
                # Inspecting 'download_z8.py' hinted at "z8" model.
                # This usually refers to dimensionality, not ratios.
            },
            "decoder": {
                "capacity": 96
            }
        },
        "training": {
            "max_steps": 1000000,
            "val_every": 1000,
            "ckpt_every": 10000
        }
    }

    config_path = os.path.join(root, "config.yaml")
    with open(config_path, 'w') as f:
        yaml.dump(config, f, sort_keys=False)
    print(f"  + {config_path} (Default Configuration)")
    
    print("\nProject Initialized!")
    print("1. Put .wav files in 'dataset_raw/'")
    print("2. Run 'python ../preprocess.py --project {}'".format(project_name))
    print("3. Run 'python ../train.py --project {}'".format(project_name))

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("name", help="Name of the training project")
    args = parser.parse_args()
    init_project(args.name)
