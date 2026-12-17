#!/usr/bin/env python3
"""Build a signed-ready flat APT repository index from the .deb files in pool/.

Writes Packages, Packages.gz and Release next to pool/. Signing (InRelease, Release.gpg) is
done afterwards with gpg. Uses only Python and dpkg-deb, so it runs the same on a Dunes PC
and on GitHub's build machines.
"""
import gzip
import hashlib
import os
import subprocess
import sys
import time

root = sys.argv[1] if len(sys.argv) > 1 else "."
pool = os.path.join(root, "pool")
debs = sorted(f for f in os.listdir(pool) if f.endswith(".deb"))
if not debs:
    sys.exit("pool/ has no .deb files")

entries = []
for name in debs:
    path = os.path.join(pool, name)
    control = subprocess.run(["dpkg-deb", "-f", path], capture_output=True, text=True, check=True).stdout.rstrip("\n")
    data = open(path, "rb").read()
    lines = [control,
             f"Filename: pool/{name}",
             f"Size: {len(data)}",
             f"MD5sum: {hashlib.md5(data).hexdigest()}",
             f"SHA1: {hashlib.sha1(data).hexdigest()}",
             f"SHA256: {hashlib.sha256(data).hexdigest()}"]
    entries.append("\n".join(lines))
packages = ("\n\n".join(entries) + "\n").encode()
open(os.path.join(root, "Packages"), "wb").write(packages)
with gzip.GzipFile(os.path.join(root, "Packages.gz"), "wb", mtime=0) as fh:
    fh.write(packages)

files = []
for fname in ("Packages", "Packages.gz"):
    b = open(os.path.join(root, fname), "rb").read()
    files.append((fname, len(b), {k: getattr(hashlib, k)(b).hexdigest() for k in ("md5", "sha1", "sha256")}))
release = [
    "Origin: Dunes Linux",
    "Label: Dunes Linux",
    "Suite: stable",
    "Codename: stable",
    "Architectures: all amd64",
    "Description: Dunes Linux updates",
    "Date: " + time.strftime("%a, %d %b %Y %H:%M:%S UTC", time.gmtime()),
]
for title, key in (("MD5Sum", "md5"), ("SHA1", "sha1"), ("SHA256", "sha256")):
    release.append(f"{title}:")
    release += [f" {h[key]} {size:>16} {fname}" for fname, size, h in files]
open(os.path.join(root, "Release"), "w").write("\n".join(release) + "\n")
print(f"indexed {len(debs)} package(s): " + ", ".join(debs))
