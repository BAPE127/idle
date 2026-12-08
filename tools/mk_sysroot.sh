#!/bin/bash
# Builds an old-glibc (Debian bullseye, glibc 2.31) arm64 sysroot with SDL2 headers/libs for cross compiling the PortMaster build.
# Usage: tools/mk_sysroot.sh [dest]   (default ./sysroot-arm64).  Needs curl, dpkg-deb, python3, xz.
set -e
DEST=${1:-sysroot-arm64}; MIRROR=http://deb.debian.org/debian; WORK=$(mktemp -d); mkdir -p "$DEST"; DEST=$(cd "$DEST" && pwd)
curl -sSf -o "$WORK/Packages.xz" $MIRROR/dists/bullseye/main/binary-arm64/Packages.xz; xz -dk "$WORK/Packages.xz"
for p in libc6 libc6-dev linux-libc-dev libgcc-s1 libcrypt1 libcrypt-dev libsdl2-2.0-0 libsdl2-dev; do
  f=$(awk -v P="$p" '$1=="Package:"{c=($2==P)} c&&$1=="Filename:"{print $2; exit}' "$WORK/Packages"); [ -n "$f" ] || { echo "missing $p"; exit 1; }
  curl -sSf -o "$WORK/p.deb" "$MIRROR/$f"; dpkg-deb -x "$WORK/p.deb" "$DEST" 2>/dev/null || true
done
# dpkg-deb refuses to unpack some absolute symlinks as links: restore them as sysroot-relative links
python3 - "$DEST" <<'P'
import os,sys
root=sys.argv[1]
for d,ds,fs in os.walk(root):
    for f in fs:
        p=os.path.join(d,f)
        if not os.path.islink(p) and os.path.getsize(p)<160 and '.so' in f:
            t=open(p,'rb').read().decode('latin1').strip()
            if t and '\n' not in t and ' ' not in t and t[0] in '/l.':
                os.remove(p); tgt=os.path.join(root,t.lstrip('/')) if t.startswith('/') else os.path.join(d,t); os.symlink(os.path.relpath(tgt,d),p)
    for f in list(fs)+list(ds):
        p=os.path.join(d,f)
        if os.path.islink(p) and os.readlink(p).startswith('/'): t=os.readlink(p); os.remove(p); os.symlink(os.path.relpath(os.path.join(root,t.lstrip('/')),d),p)
P
echo "sysroot ready: $DEST"
