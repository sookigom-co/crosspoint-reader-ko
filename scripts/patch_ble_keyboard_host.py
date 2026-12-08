"""
PlatformIO pre-build script: apply CrossPoint's FreeInk SDK BleKeyboardHost patch.

The patch makes the BLE host offer Secure Connections (see its header). The
script edits the freeink-sdk working tree, skips a tree that already has the
change and fails the build when the pinned SDK no longer matches.
"""

Import("env")  # noqa: F821 (SCons-injected global)
import os
import subprocess

PROJECT_DIR = env["PROJECT_DIR"]  # noqa: F821
SDK_DIR = os.path.join(PROJECT_DIR, "freeink-sdk")
PATCH = os.path.join(PROJECT_DIR, "scripts", "ble_keyboard_host_patches", "0001-offer-secure-connections.patch")


def git_apply(*args):
    return subprocess.run(["git", "apply", *args, PATCH], cwd=SDK_DIR, capture_output=True, text=True)


if git_apply("--check", "--reverse").returncode != 0:
    result = git_apply()
    if result.returncode != 0:
        raise SystemExit("ERROR: BleKeyboardHost patch does not apply to freeink-sdk:\n" + result.stderr)
    print("Applied BleKeyboardHost patch")
