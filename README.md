# Linux Sys-Guard

A lightweight, hybrid system monitoring and alerting daemon built for Linux environments. It combines a low-overhead **C collector** reading directly from the Linux `/proc` virtual filesystem with a **Python analysis and alerting engine**.

## Architecture

```text
+-------------------------------------------------------------------+
|                        Linux Kernel (/proc)                       |
|      /proc/stat          /proc/meminfo       /proc/[pid]/status   |
+-------------------------------------------------------------------+
                                  |
                                  v  (Direct syscall & file I/O)
+-------------------------------------------------------------------+
|                   C Collector (collector/main.c)                  |
|   - Calculates CPU usage delta over 500ms interval                |
|   - Parses total/available physical memory                        |
|   - Scans numeric PID directories & sorts top processes by VmRSS  |
+-------------------------------------------------------------------+
                                  |
                                  v  (Structured JSON via stdout)
+-------------------------------------------------------------------+
|                 Python Engine (engine/analyzer.py)                |
|   - Evaluates metrics against YAML thresholds                     |
|   - Dispatches real-time alerts via Discord/Telegram webhooks     |
+-------------------------------------------------------------------+