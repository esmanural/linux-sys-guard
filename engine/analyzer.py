import json
import subprocess
import time
import yaml
from pathlib import Path

CONFIG_PATH = Path(__file__).parent / "config.yaml"
COLLECTOR_BIN = Path(__file__).resolve().parent.parent / "collector" / "sys_collector"


def load_config():
    with open(CONFIG_PATH, "r") as f:
        return yaml.safe_load(f)


def get_system_metrics():
    # Execute the C binary to read Linux /proc metrics and parse JSON output
    result = subprocess.run([str(COLLECTOR_BIN)], capture_output=True, text=True, check=True)
    return json.loads(result.stdout.strip())


def main():
    config = load_config()
    mem_threshold = config["thresholds"]["mem_used_percent"]
    interval = config["check_interval_seconds"]

    print(f"[INFO] Linux Sys-Guard started. Memory alert threshold: {mem_threshold}%")

    while True:
        try:
            metrics = get_system_metrics()
            used = metrics["mem_used_percent"]
            avail = metrics["mem_available_mb"]
            total = metrics["mem_total_mb"]

            status = "ALERT" if used >= mem_threshold else "OK"
            print(f"[{status}] RAM Usage: {used:.2f}% ({total - avail} MB / {total} MB)")

        except Exception as e:
            print(f"[ERROR] Failed to collect metrics: {e}")

        time.sleep(interval)


if __name__ == "__main__":
    main()