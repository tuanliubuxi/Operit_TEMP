#!/usr/bin/env python3
"""Download Android SDK cmdline-tools, platform-34, build-tools, NDK into ~/android-sdk."""
import os, sys, urllib.request, zipfile, shutil, subprocess

SDK = os.path.expanduser("~/android-sdk")
DL = "/tmp/android-dl"
os.makedirs(SDK, exist_ok=True)
os.makedirs(DL, exist_ok=True)

REPO = "https://dl.google.com/android/repository/"

def fetch(name, url, dest=None):
    dest = dest or os.path.join(DL, name)
    if os.path.exists(dest) and os.path.getsize(dest) > 1024:
        print(f"  cached {name} ({os.path.getsize(dest)//1024} KB)")
        return dest
    print(f"  GET {url}")
    tmp = dest + ".part"
    with urllib.request.urlopen(url, timeout=120) as r, open(tmp, "wb") as f:
        shutil.copyfileobj(r, f, length=1 << 20)
    os.replace(tmp, dest)
    print(f"  -> {os.path.getsize(dest)//1024} KB")
    return dest

def unzip_to(zpath, outdir):
    os.makedirs(outdir, exist_ok=True)
    with zipfile.ZipFile(zpath) as z:
        z.extractall(outdir)

def find_top(zpath):
    with zipfile.ZipFile(zpath) as z:
        return sorted({n.split("/")[0] for n in z.namelist() if n and not n.startswith("/")})[0]

# 1) cmdline-tools  ->  SDK/cmdline-tools/latest
cmd_url = REPO + "commandlinetools-linux-11076708_latest.zip"
zp = fetch("cmdline-tools.zip", cmd_url)
top = find_top(zp)
print("  cmdline top:", top)
ct = os.path.join(SDK, "cmdline-tools", "latest")
if os.path.exists(ct):
    shutil.rmtree(ct)
unzip_to(zp, os.path.join(SDK, "cmdline-tools"))
os.rename(os.path.join(SDK, "cmdline-tools", top), ct)

# 2) platform-34  ->  SDK/platforms/android-34
plat_url = REPO + "platform-34_r02.zip"
zp = fetch("platform-34.zip", plat_url)
plat_dir = os.path.join(SDK, "platforms", "android-34")
if os.path.exists(plat_dir):
    shutil.rmtree(plat_dir)
unzip_to(zp, plat_dir)
print("  platform installed:", os.path.exists(os.path.join(plat_dir, "android.jar")))

# 3) build-tools 34.0.0  ->  SDK/build-tools/34.0.0
bt_url = REPO + "build-tools_r34-linux.zip"
zp = fetch("build-tools-34.zip", bt_url)
bt_dir = os.path.join(SDK, "build-tools", "34.0.0")
if os.path.exists(bt_dir):
    shutil.rmtree(bt_dir)
unzip_to(zp, bt_dir)
print("  build-tools installed:", os.path.exists(os.path.join(bt_dir, "aapt2")))

# 4) NDK 27.0.12077973  ->  SDK/ndk/27.0.12077973
ndk_url = REPO + "android-ndk-r27c-linux.zip"
zp = fetch("ndk-r27c.zip", ndk_url)
ndk_dir = os.path.join(SDK, "ndk", "27.0.12077973")
if os.path.exists(ndk_dir):
    shutil.rmtree(ndk_dir)
os.makedirs(os.path.dirname(ndk_dir), exist_ok=True)
top = find_top(zp)
print("  ndk top:", top)
unzip_to(zp, os.path.join(SDK, "ndk", "_tmp"))
os.rename(os.path.join(SDK, "ndk", "_tmp", top), ndk_dir)
shutil.rmtree(os.path.join(SDK, "ndk", "_tmp"))
print("  ndk installed:", os.path.exists(os.path.join(ndk_dir, "ndk-build")))

print("DONE", SDK)
