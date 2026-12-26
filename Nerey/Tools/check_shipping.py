"""Пуска готовата игра и я управлява с истинска мишка и клавиатура: предупреждение, меню, интро, събуждане, часовник, ходене, пауза.
Снима всяка стъпка и я затваря нормално. Ако друг прозорец излезе отпред, спира, без да натиска нищо.

Пускане от корена: uv run --with pillow python Nerey/Tools/check_shipping.py <път до истинския exe, с наклонени наляво черти> <папка за снимките>
"""
import ctypes as C, subprocess, sys, time
from ctypes import wintypes as W
from PIL import ImageGrab
U=C.WinDLL('user32'); U.SetProcessDPIAware()
exe,out=sys.argv[1:3]
class MI(C.Structure): _fields_=[('dx',W.LONG),('dy',W.LONG),('data',W.DWORD),('flags',W.DWORD),('time',W.DWORD),('extra',C.c_void_p)]
class KI(C.Structure): _fields_=[('vk',W.WORD),('scan',W.WORD),('flags',W.DWORD),('time',W.DWORD),('extra',C.c_void_p)]
class UN(C.Union): _fields_=[('mi',MI),('ki',KI)]
class IN(C.Structure): _fields_=[('type',W.DWORD),('u',UN)]
def key(scan,hold=0.08):
    for f in (8,10):
        i=IN(1); i.u.ki=KI(0,scan,f,0,None); U.SendInput(1,C.byref(i),C.sizeof(i)); time.sleep(hold)
p=subprocess.Popen([exe]); 
def window():
    r=[]
    def v(h,_):
        o=W.DWORD(); U.GetWindowThreadProcessId(h,C.byref(o))
        if o.value==p.pid and U.IsWindowVisible(h): r.append(h)
        return True
    U.EnumWindows(C.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)(v),0); return r[0] if r else None
def front():
    if U.GetForegroundWindow()!=h: raise SystemExit('прозорецът не е отпред: спирам, без да пипам друго')
def rect():
    q=W.RECT(); U.GetWindowRect(h,C.byref(q)); return q.left,q.top,q.right,q.bottom
def shot(n): 
    im=ImageGrab.grab(rect(),all_screens=True).convert('RGB'); im.resize((960,540)).save(f'{out}/ship_{n}.png')
def click(x,y):
    front(); l,t,r,b=rect(); U.SetCursorPos(int(l+(r-l)*x),int(t+(b-t)*y)); time.sleep(.25)
    for f in (2,4):
        i=IN(0); i.u.mi=MI(0,0,0,f,0,None); U.SendInput(1,C.byref(i),C.sizeof(i)); time.sleep(.08)
time.sleep(9); h=window(); print('window',rect())
try:
    U.SetForegroundWindow(h); time.sleep(.5); front()
    shot('1_warning'); click(.385,.712); time.sleep(2.5); shot('2_menu')
    click(.19,.49); time.sleep(3); shot('3_intro'); front(); key(0x39); time.sleep(12); shot('4_awake')
    front(); key(0x0F); time.sleep(1.5); shot('5_lowered'); front()
    key(0x11,1.2); time.sleep(.5); shot('6_walked'); front(); key(0x01); time.sleep(1); shot('7_pause')
finally:
    U.PostMessageW(h,0x10,0,0)
    try: print('exit',p.wait(20))
    except subprocess.TimeoutExpired: print('не се затвори сама, PID',p.pid)
