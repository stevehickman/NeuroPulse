#!/usr/bin/env python3
"""watch.py <workspace> <out> <ready> — record every tracked file a CI job opens read-only.

NP-SW-CI-001 §6.22.9. Started by start.js after the job's checkout and stopped by stop.js
at the end of the job. It puts one inotify watch on every directory that holds a tracked
file (git ls-files) and records IN_CLOSE_NOWRITE on the files in them: the kernel raises
that when a file opened without write access is closed, whichever process opened it,
inside a container through a bind mount, through io_uring, or by exec. A file opened for
writing raises IN_CLOSE_WRITE instead and is not a read.

On SIGTERM it drains the queue and writes <out>:

    # np-trace v1 <complete|overflow> lost=<dir>,<dir>
    <tracked path>
    ...

`overflow` means the kernel's event queue overflowed and some reads were lost, so the job's
reads are a lower bound. `lost=` names directories that were deleted while watched (their
watch went with them); a directory recreated later is watched again, but reads in between
are not seen. Standard library only: python3 is on every Linux runner image.
"""
import ctypes
import os
import select
import signal
import struct
import subprocess
import sys

IN_CLOSE_NOWRITE = 0x00000010
IN_IGNORED = 0x00008000
IN_Q_OVERFLOW = 0x00004000
IN_ISDIR = 0x40000000
IN_NONBLOCK = 0o4000
IN_CLOEXEC = 0o2000000
EVENT = struct.Struct("iIII")


def main() -> int:
    ws, out, ready = sys.argv[1], sys.argv[2], sys.argv[3]
    ws_b = os.fsencode(os.path.realpath(ws))
    listing = subprocess.run(["git", "-C", ws, "ls-files", "-z"], capture_output=True, check=True).stdout
    tracked = {p for p in listing.split(b"\0") if p}
    dirs = sorted({os.path.dirname(p) for p in tracked})

    libc = ctypes.CDLL(None, use_errno=True)
    fd = libc.inotify_init1(IN_NONBLOCK | IN_CLOEXEC)
    if fd < 0:
        raise OSError(ctypes.get_errno(), "inotify_init1")

    wd_dir: dict[int, bytes] = {}
    lost: set[bytes] = set()
    gone: set[bytes] = set()

    def watch(d: bytes) -> bool:
        wd = libc.inotify_add_watch(fd, os.path.join(ws_b, d) if d else ws_b, IN_CLOSE_NOWRITE)
        if wd < 0:
            return False
        wd_dir[wd] = d
        return True

    for d in dirs:
        if not watch(d):
            # A tracked directory that cannot be watched is a hole in every answer; refuse to start.
            raise OSError(ctypes.get_errno(), f"inotify_add_watch {os.fsdecode(d)}")

    stop = False

    def on_term(_sig, _frm):
        nonlocal stop
        stop = True

    signal.signal(signal.SIGTERM, on_term)
    signal.signal(signal.SIGINT, on_term)

    read: set[bytes] = set()
    overflow = False

    def drain() -> None:
        nonlocal overflow
        while True:
            try:
                buf = os.read(fd, 1 << 20)
            except BlockingIOError:
                return
            off = 0
            while off < len(buf):
                wd, mask, _cookie, n = EVENT.unpack_from(buf, off)
                name = buf[off + EVENT.size: off + EVENT.size + n].rstrip(b"\0")
                off += EVENT.size + n
                if mask & IN_Q_OVERFLOW:
                    overflow = True
                    continue
                if mask & IN_IGNORED:
                    d = wd_dir.pop(wd, None)
                    if d is not None:
                        lost.add(d)
                        gone.add(d)
                    continue
                if mask & IN_ISDIR or not (mask & IN_CLOSE_NOWRITE):
                    continue
                d = wd_dir.get(wd)
                if d is None:
                    continue
                p = os.path.join(d, name) if d else name
                if p in tracked:
                    read.add(p)

    with open(ready, "w") as f:
        f.write(f"{len(dirs)} directories\n")

    while not stop:
        try:
            select.select([fd], [], [], 0.5)
        except InterruptedError:
            pass
        drain()
        for d in sorted(gone):
            if os.path.isdir(os.path.join(ws_b, d)) and watch(d):
                gone.discard(d)
    drain()

    tmp = out + ".tmp"
    with open(tmp, "wb") as f:
        status = b"overflow" if overflow else b"complete"
        f.write(b"# np-trace v1 " + status + b" lost=" + b",".join(sorted(lost)) + b"\n")
        for p in sorted(read):
            f.write(p + b"\n")
    os.replace(tmp, out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
