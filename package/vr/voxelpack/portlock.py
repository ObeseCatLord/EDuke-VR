"""An exclusive lock on an open file that also works on Windows (no fcntl there): several builders may share a
pack folder on Linux; on Windows the launcher's builds run one at a time, so a lock that cannot be taken is not
fatal there."""


def exclusive(handle):
    try:
        import fcntl
    except ImportError:                   # Windows
        import msvcrt
        try:
            msvcrt.locking(handle.fileno(), msvcrt.LK_LOCK, 1)
        except OSError:
            pass
        return
    fcntl.flock(handle, fcntl.LOCK_EX)
