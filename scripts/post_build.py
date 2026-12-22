# pyright: reportMissingImports=false
"""
Post-build script for the iHeater RP2040 firmware.

Copies firmware.uf2 to firmware/firmware_v<version>.uf2 after each build.
Publishing to flasher-portal is not configured for this product.
"""

import os
import re
import shutil
from SCons.Script import DefaultEnvironment  # type: ignore

GREEN = "\033[92m"
BLUE = "\033[94m"
RESET = "\033[0m"

env = DefaultEnvironment()
proj_dir = env.subst("$PROJECT_DIR")
build_dir = env.subst("$BUILD_DIR")
ver_hdr = os.path.join(proj_dir, "src", "version.h")
out_dir = os.path.join(proj_dir, "firmware")


def extract_version_from_header(path: str) -> str:
    try:
        txt = open(path, "r", encoding="utf-8").read()
    except Exception:
        return "0.0.0"
    m = re.search(r'#\s*define\s+VERSION_STR\s+"([^"]+)"', txt)
    if m:
        return m.group(1).strip()
    major = re.search(r"#\s*define\s+VERSION_MAJOR\s+(\d+)", txt)
    minor = re.search(r"#\s*define\s+VERSION_MINOR\s+(\d+)", txt)
    patch = re.search(r"#\s*define\s+VERSION_PATCH\s+(\d+)", txt)
    return f"{major.group(1)}.{minor.group(1)}.{patch.group(1)}" if major and minor and patch else "0.0.0"


def _save_copy(src_path: str):
    version = extract_version_from_header(ver_hdr)
    filename = f"firmware_v{version}.uf2"
    os.makedirs(out_dir, exist_ok=True)
    local_dst = os.path.join(out_dir, filename)
    print(f"{BLUE}[iHeater] Copying {filename}...{RESET}")
    shutil.copy2(src_path, local_dst)
    print(f"{GREEN}[iHeater] {filename} → {local_dst}{RESET}")


def post_action(target, source, env):
    built = getattr(target[0], "get_abspath", lambda: str(target[0]))()
    root, ext = os.path.splitext(built)
    uf2 = root + ".uf2" if ext.lower() != ".uf2" else built
    if not os.path.isfile(uf2):
        uf2 = os.path.join(build_dir, "firmware.uf2")
    if os.path.isfile(uf2):
        _save_copy(uf2)
    else:
        print("[post_build] UF2 not found; skipping.")


env.AddPostAction("${BUILD_DIR}/${PROGNAME}.elf", post_action)
env.AddPostAction("${BUILD_DIR}/firmware.uf2", post_action)
