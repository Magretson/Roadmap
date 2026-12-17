"""Reject cross-builds whose final x64 addresses violate SIMD alignment."""
import re
import subprocess
import sys

def check(path):
    listing = subprocess.check_output(["objdump", "-d", path], text=True)
    problems = []
    count = 0
    for line in listing.splitlines():
        if "(%rip)" not in line:
            continue
        match = re.search(r"\b(v?mov(?:ap[sd]|dqa(?:32|64)?|ntdqa))\b.*#\s*([0-9a-fA-F]+)",line)
        if not match:
            continue
        count += 1
        alignment = 64 if "%zmm" in line else 32 if "%ymm" in line else 16
        if int(match[2],16) % alignment:
            problems.append(f"{alignment}-byte alignment required: {line.strip()}")
    if not count:
        raise SystemExit("No aligned RIP-relative instructions found. Check disassembler output.")
    if problems:
        raise SystemExit("\n".join(problems))
    print(f"Checked {count} aligned SIMD references in {path}.")

if __name__ == "__main__":
    check(sys.argv[1])
