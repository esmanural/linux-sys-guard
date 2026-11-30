import json
import subprocess
import time
import requests
import yaml
from pathlib import Path

CONFIG_PATH = Path(__file__).parent / "config.yaml"
COLLECTOR_BIN = Path(__file__).resolve().parent.parent / "collector" / "sys_collector"


def load_config():
    with open(CONFIG_PATH, "r") as f:
        return yaml.safe_load(f)


def get_system_metrics():
    result = subprocess.run([str(COLLECTOR_BIN)], capture_output=True, text=True, check=True)
    return json.loads(result.stdout.strip())


def send_webhook_alert(webhook_url, message):
    if not webhook_url:
        return
    try:
        # Compatible with both Discord ("content") and generic JSON webhooks ("text")
        payload = {"content": message, "text": message}
        requests.post(webhook_url, json=payload, timeout=5)
    except Exception as e:
        print(f"[WARN] Failed to send webhook alert: {e}")


def main():
    config = load_config()
    cpu_threshold = config["thresholds"]["cpu_used_percent"]
    mem_threshold = config["thresholds"]["mem_used_percent"]
    interval = config["check_interval_seconds"]
    webhook_url = config.get("webhook_url", "").strip()

    print(f"[INFO] Linux Sys-Guard started. Thresholds -> CPU: {cpu_threshold}%, RAM: {mem_threshold}%")

    while True:
        try:
            metrics = get_system_metrics()
            cpu_used = metrics["cpu_used_percent"]
            mem_used = metrics["mem_used_percent"]
            avail = metrics["mem_available_mb"]
            total = metrics["mem_total_mb"]
            top_procs = metrics.get("top_processes", [])

            procs_summary = ", ".join(
                f"{p['name']}(PID:{p['pid']}, {p['mem_mb']:.1f}MB)" for p in top_procs
            ) or "none"

            is_alert = (cpu_used >= cpu_threshold) or (mem_used >= mem_threshold)
            status = "ALERT" if is_alert else "OK"

            log_line = (
                f"[{status}] CPU: {cpu_used:.2f}% | "
                f"RAM: {mem_used:.2f}% ({total - avail} MB / {total} MB) | "
                f"Top Procs: [{procs_summary}]"
            )
            print(log_line)

            if is_alert:
                send_webhook_alert(webhook_url, f"🚨 **Linux Sys-Guard Alert**\n{log_line}")

        except Exception as e:
            print(f"[ERROR] Failed to collect metrics: {e}")

        time.sleep(interval)


if __name__ == "__main__":
    main()