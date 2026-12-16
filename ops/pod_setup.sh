#!/bin/bash
# Idempotent pod setup (run ON the pod): Node 22, Chrome, ffmpeg, GL loader libs. ~2 min on a fresh pod.
set -e; export DEBIAN_FRONTEND=noninteractive
command -v node >/dev/null || { curl -fsSL https://nodejs.org/dist/v22.12.0/node-v22.12.0-linux-x64.tar.xz | tar -xJ -C /opt; ln -sf /opt/node-v22.12.0-linux-x64/bin/* /usr/local/bin/; }
command -v google-chrome >/dev/null || { curl -fsSLo /root/chrome.deb https://dl.google.com/linux/direct/google-chrome-stable_current_amd64.deb; apt-get update -qq >/dev/null; apt-get install -y -qq /root/chrome.deb >/dev/null; }
dpkg -s libegl1 ffmpeg rsync >/dev/null 2>&1 || { apt-get update -qq >/dev/null; apt-get install -y -qq libegl1 libgles2 libgl1 libglvnd0 ffmpeg rsync xz-utils >/dev/null; }
mkdir -p /root/polis; echo "pod ready: $(node -v), $(google-chrome --version), $(nvidia-smi --query-gpu=name --format=csv,noheader)"
