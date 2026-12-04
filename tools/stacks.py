"""Prints where the threads of a running 32-bit process are: EIP and the return addresses into the game exe found on
each stack (a rough call stack, for hangs). Read-only, the threads are suspended for a moment.

Usage: python tools/stacks.py [process name, default DragonThroneGame.exe]"""
import ctypes
import ctypes.wintypes as w
import sys

k = ctypes.WinDLL('kernel32', use_last_error=True)
name = (sys.argv[1] if len(sys.argv) > 1 else 'DragonThroneGame.exe').lower()


class PE32(ctypes.Structure):
    _fields_ = [('dwSize', w.DWORD), ('cntUsage', w.DWORD), ('th32ProcessID', w.DWORD), ('th32DefaultHeapID', ctypes.c_void_p),
                ('th32ModuleID', w.DWORD), ('cntThreads', w.DWORD), ('th32ParentProcessID', w.DWORD),
                ('pcPriClassBase', w.LONG), ('dwFlags', w.DWORD), ('szExeFile', ctypes.c_char * 260)]


class TE32(ctypes.Structure):
    _fields_ = [('dwSize', w.DWORD), ('cntUsage', w.DWORD), ('th32ThreadID', w.DWORD), ('th32OwnerProcessID', w.DWORD),
                ('tpBasePri', w.LONG), ('tpDeltaPri', w.LONG), ('dwFlags', w.DWORD)]


class WOW64_CONTEXT(ctypes.Structure):
    _fields_ = [('ContextFlags', w.DWORD), ('Dr', w.DWORD * 6), ('FloatSave', ctypes.c_byte * 112),
                ('SegGs', w.DWORD), ('SegFs', w.DWORD), ('SegEs', w.DWORD), ('SegDs', w.DWORD),
                ('Edi', w.DWORD), ('Esi', w.DWORD), ('Ebx', w.DWORD), ('Edx', w.DWORD), ('Ecx', w.DWORD), ('Eax', w.DWORD),
                ('Ebp', w.DWORD), ('Eip', w.DWORD), ('SegCs', w.DWORD), ('EFlags', w.DWORD), ('Esp', w.DWORD),
                ('SegSs', w.DWORD), ('ExtendedRegisters', ctypes.c_byte * 512)]


k.CreateToolhelp32Snapshot.restype = w.HANDLE
k.OpenThread.restype = w.HANDLE
k.OpenProcess.restype = w.HANDLE
snap = k.CreateToolhelp32Snapshot(2, 0)
pe = PE32(dwSize=ctypes.sizeof(PE32))
pid = None
ok = k.Process32First(snap, ctypes.byref(pe))
while ok:
    if pe.szExeFile.decode().lower() == name: pid = pe.th32ProcessID
    ok = k.Process32Next(snap, ctypes.byref(pe))
if not pid: sys.exit(f'{name} not running')
proc = k.OpenProcess(0x0410, False, pid)
snap = k.CreateToolhelp32Snapshot(4, 0)
te = TE32(dwSize=ctypes.sizeof(TE32))
ok = k.Thread32First(snap, ctypes.byref(te))
while ok:
    if te.th32OwnerProcessID == pid:
        h = k.OpenThread(0x005A, False, te.th32ThreadID)
        k.Wow64SuspendThread(h)
        c = WOW64_CONTEXT(ContextFlags=0x10007)
        k.Wow64GetThreadContext(h, ctypes.byref(c))
        buf = (w.DWORD * 4096)()
        got = ctypes.c_size_t()
        k.ReadProcessMemory(proc, ctypes.c_void_p(c.Esp), buf, ctypes.sizeof(buf), ctypes.byref(got))
        k.ResumeThread(h)
        rets = [f'{v:06x}' for v in buf[:got.value // 4] if 0x401000 <= v < 0x687000][:24]
        print(f'thread {te.th32ThreadID}: eip {c.Eip:08x} esp {c.Esp:08x}  game addresses on stack: {" ".join(rets)}')
        k.CloseHandle(h)
    ok = k.Thread32Next(snap, ctypes.byref(te))
