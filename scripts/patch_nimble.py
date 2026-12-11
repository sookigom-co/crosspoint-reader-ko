"""Patch NimBLE-Arduino 2.5.1: make the host stop survive deinit/init cycles and save re-paired bonds.

NimBLE-Arduino 2.5.1 keeps the stop procedure's listener list and connection count in
statics that a host init never clears. A stop that did not complete leaves nimble_port_stop's
static listener on the list; the next stop inserts the same node again, the list points at
itself, ble_hs_stop_done calls the release callback until the counting semaphore is full,
and npl_freertos_sem_release asserts (ret == pdPASS). The radio is stopped and started on
every chapter build that runs short of heap, so a book could hit this on each section.

The patch: registering a listener that is already on the list is a no-op, a host init starts
with an empty list and a zero count, and every stop recounts its connections (as upstream
mynewt-nimble b9035d28 does). ble_hs_stop_dup_registrations counts skipped duplicates.

The stop patch matches exact text; the bond store patch (scripts/nimble_patches/) is hash-pinned.
"""

import hashlib
import os
import subprocess
from pathlib import Path

Import("env")


PROJECT_DIR = Path(env.subst("$PROJECT_DIR"))
MARKER = "/* CrossPoint: stop listener guard */"

REPLACEMENTS = [
    (
        "static struct ble_npl_callout ble_hs_stop_terminate_tmo;\n",
        "static struct ble_npl_callout ble_hs_stop_terminate_tmo;\n"
        f"{MARKER}\n"
        "volatile uint32_t ble_hs_stop_dup_registrations;\n",
    ),
    (
        "    BLE_HS_DBG_ASSERT(fn != NULL);\n\n"
        "    listener->fn = fn;\n",
        "    BLE_HS_DBG_ASSERT(fn != NULL);\n\n"
        "    struct ble_hs_stop_listener *cur;\n"
        "    SLIST_FOREACH(cur, &ble_hs_stop_listeners, link) {\n"
        "        if (cur == listener) {\n"
        "            ble_hs_stop_dup_registrations++;\n"
        "            listener->fn = fn;\n"
        "            listener->arg = arg;\n"
        "            return;\n"
        "        }\n"
        "    }\n\n"
        "    listener->fn = fn;\n",
    ),
    (
        "    ble_hs_lock();\n"
        "    ble_hs_conn_foreach(ble_hs_stop_terminate_conn, NULL);\n",
        "    ble_hs_stop_conn_cnt = 0;\n\n"
        "    ble_hs_lock();\n"
        "    ble_hs_conn_foreach(ble_hs_stop_terminate_conn, NULL);\n",
    ),
    (
        "ble_hs_stop_init(void)\n{\n",
        "ble_hs_stop_init(void)\n{\n"
        "    SLIST_INIT(&ble_hs_stop_listeners);\n"
        "    ble_hs_stop_conn_cnt = 0;\n",
    ),
]


def patch_stop(path: Path) -> None:
    text = path.read_text()
    if MARKER in text:
        return
    for old, new in REPLACEMENTS:
        if text.count(old) != 1:
            raise SystemExit(f"patch_nimble: unexpected source in {path} (looking for {old.splitlines()[0]!r})")
        text = text.replace(old, new)
    path.write_text(text)
    print(f"Patched NimBLE host stop: {path.relative_to(PROJECT_DIR)}")


STORE_PATCH = PROJECT_DIR / "scripts" / "nimble_patches" / "0001-save-rewritten-bonds.patch"
STORE_SRC = Path("src/nimble/nimble/host/store/config/src")
# Reviewed NimBLE-Arduino 2.5.1 bytes. An upgrade requires re-reviewing the patch and hashes.
STORE_CONFIG_SHA256 = "58c2ae0008aa8f44c4ed2cad45c3b7f5a4756b97e1f056655c8b215da31218d2"
STORE_NVS_UPSTREAM_SHA256 = "e4d61d3b6403e263d40f2f498c4d6ac64ee1727ccd3fd6f040ba0e1908c26144"
STORE_NVS_PATCHED_SHA256 = "148ef62c1b5adcbfcb3e9cdd89702c41951255e3f96317480f9b400e771d99d3"


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def store_needs_patch(lib: Path) -> bool:
    config_c = lib / STORE_SRC / "ble_store_config.c"
    nvs_c = lib / STORE_SRC / "ble_store_nvs.c"
    if digest(config_c) != STORE_CONFIG_SHA256:
        raise SystemExit(f"patch_nimble: unreviewed source {config_c}")
    current = digest(nvs_c)
    if current not in (STORE_NVS_UPSTREAM_SHA256, STORE_NVS_PATCHED_SHA256):
        raise SystemExit(f"patch_nimble: unreviewed source {nvs_c}")
    return current == STORE_NVS_UPSTREAM_SHA256


def patch_store(lib: Path) -> None:
    nvs_c = lib / STORE_SRC / "ble_store_nvs.c"
    # Keep git from finding this project's repository above the library.
    git_env = dict(os.environ, GIT_CEILING_DIRECTORIES=str(lib.parent), GIT_CONFIG_NOSYSTEM="1",
                   GIT_CONFIG_GLOBAL=os.devnull)
    result = subprocess.run(["git", "apply", str(STORE_PATCH)], cwd=lib, env=git_env, capture_output=True, text=True)
    if result.returncode != 0 or digest(nvs_c) != STORE_NVS_PATCHED_SHA256:
        raise SystemExit(f"patch_nimble: {STORE_PATCH.name} failed on {nvs_c}\n{result.stderr}")
    print(f"Patched NimBLE bond store: {nvs_c.relative_to(PROJECT_DIR)}")


nimble_libs = sorted(PROJECT_DIR.glob(".pio/libdeps/*/NimBLE-Arduino"))
# Check every copy before changing any of them.
unpatched_stores = [lib for lib in nimble_libs if store_needs_patch(lib)]
for lib in nimble_libs:
    patch_stop(lib / "src/nimble/nimble/host/src/ble_hs_stop.c")
for lib in unpatched_stores:
    patch_store(lib)
