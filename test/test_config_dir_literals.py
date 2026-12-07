"""Fail when firmware code spells the pre-/.config SD folder outside the files that handle the old name."""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCANNED = ("src", "lib")
SUFFIXES = {".c", ".cpp", ".h", ".hpp"}
# The protected-path list keeps the old spellings on purpose; the helper defines them.
ALLOWED = {
    Path("src/network/ProtectedPaths.h"),
    Path("lib/FsHelpers/LegacyConfigPath.h"),
}
# A quote right before the path marks a string literal rather than a comment.
LITERAL = re.compile(r'"/\.crosspoint')


def main() -> int:
    offenders = []
    for top in SCANNED:
        for path in sorted((ROOT / top).rglob("*")):
            if path.suffix not in SUFFIXES or path.relative_to(ROOT) in ALLOWED:
                continue
            lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
            for number, line in enumerate(lines, 1):
                if LITERAL.search(line):
                    offenders.append(f"{path.relative_to(ROOT)}:{number}: {line.strip()}")
    if offenders:
        print("Old config folder literal; use /.config/crosspoint (see lib/FsHelpers/LegacyConfigPath.h):")
        print("\n".join(offenders))
        return 1
    print("no /.crosspoint literals outside the legacy-aware files")
    return 0


if __name__ == "__main__":
    sys.exit(main())
