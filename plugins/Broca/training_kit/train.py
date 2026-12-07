import os
import argparse
import subprocess
import sys

def train(project_path, gpu):
    config_path = os.path.join(project_path, "config.yaml")
    run_dir = os.path.join(project_path, "checkpoints")
    
    if not os.path.exists(config_path):
        print("Error: config.yaml not found. Run init_project.py first.")
        return

    # Construct RAVE command
    # Assuming 'rave' is in the path or runnable via python -m rave
    cmd = [
        "rave", "train",
        "--config", config_path,
        "--db_path", os.path.join(project_path, "dataset_ready"),
        "--name", "broca_training",
        "--val_every", "1000",
        "--gpu", str(gpu)
    ]
    
    # Override run directory if rave supports it via cli, otherwise it uses 'runs/' usually.
    # We will just run it. RAVE handles directory creation.
    
    print(f"Starting Training for {project_path}...")
    print(f"Command: {' '.join(cmd)}")
    
    try:
        subprocess.run(cmd, check=True)
    except subprocess.CalledProcessError as e:
        print(f"Training failed: {e}")
    except FileNotFoundError:
        print("Error: 'rave' command not found. Please install acids-rave.")

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", required=True, help="Path to project folder")
    parser.add_argument("--gpu", default="-1", help="GPU ID to use (-1 for CPU)")
    args = parser.parse_args()
    train(args.project, args.gpu)
