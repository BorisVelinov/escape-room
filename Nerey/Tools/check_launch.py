"""Пуска готовата игра много пъти, затваря я нормално и брои колко пъти е замръзнала при старта.

Пускане от корена: python Nerey/Tools/check_launch.py <път до истинския exe> <брой>
Истинският exe е в Nerey/Binaries/Win64 на билда, а не малкият Nerey.exe отпред.
"""
import ctypes as C
import subprocess
import sys
import time
from ctypes import wintypes as W

KERNEL, USER = C.WinDLL("kernel32"), C.WinDLL("user32")


def cpu(process):
    times = [W.FILETIME() for _ in range(4)]
    KERNEL.GetProcessTimes(C.c_void_p(int(process._handle)), *[C.byref(t) for t in times])
    return sum(t.dwHighDateTime << 32 | t.dwLowDateTime for t in times[2:]) / 1e7


def close(pid):
    """Като Alt+F4: насилственото прекъсване може да замрази следващото пускане."""
    def visit(window, _):
        owner = W.DWORD()
        USER.GetWindowThreadProcessId(window, C.byref(owner))
        if owner.value == pid and USER.IsWindowVisible(window):
            USER.PostMessageW(window, 0x10, 0, 0)
        return True
    USER.EnumWindows(C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)(visit), 0)


def main(exe, count):
    marks = ""
    for _ in range(count):
        process = subprocess.Popen([exe])
        time.sleep(5.8)
        before = cpu(process)
        time.sleep(1)
        frozen = cpu(process) - before < 0.15
        marks += "X" if frozen else "."
        if not frozen:
            close(process.pid)
        try:
            process.wait(0.1 if frozen else 8)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
        time.sleep(0.6)
    print(f"LAUNCH: {marks.count('X')} замръзвания от {count}  {marks}")


sys.stdout.reconfigure(encoding="utf-8")
main(sys.argv[1], int(sys.argv[2]))
