"""Plays a storyboard on an emulated watch and records the images for the store.

Needs Pillow and the Pebble SDK. Run one watch at a time, with nothing else busy:
    python3 tools/record_store_images.py <platform> <pbw> <store dir> <check dir> <uuid> [stills]
Images for checking by eye, not for the store, go in <check dir>.
"""
import glob, hashlib, os, re, socket, subprocess, sys, tempfile, threading, time
from datetime import datetime
from PIL import Image
P, PBW, OUT, CHECK, UUID = sys.argv[1:6]; STILLS_ONLY = sys.argv[6:] == ['stills']
EMU = ['--emulator', P, '--vnc']; os.makedirs(CHECK, exist_ok=True)
SIZE = {'emery': (200, 228), 'gabbro': (260, 260), 'chalk': (180, 180)}.get(P, (144, 168))
COLOR = P not in ('aplite', 'diorite', 'flint'); HOLD = 1.4; QUIET = 0.9

def pebble(*a):
    r = subprocess.run(['pebble', a[0], *EMU, *a[1:]], stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=200)
    if r.returncode: sys.exit(f'{P}: {a} failed: {(r.stdout + r.stderr)[-400:]}')
def at(t): pebble('emu-set-time', str(int(datetime.fromisoformat('2026-12-16T' + t).timestamp())))
def conf(**k):
    ints = [f'{a[1:]}={v}' for a, v in k.items() if a[0] == 'i']; strs = [f'{a[1:]}={v}' for a, v in k.items() if a[0] == 's']
    pebble('send-app-message', '--app-uuid', UUID, *(['--int', *ints] if ints else []), *(['--string', *strs] if strs else []))

def monitor_port():
    ps = subprocess.run(['ps', '-eo', 'args'], capture_output=True, text=True).stdout
    for line in ps.splitlines():
        m = 'qemu' in line and re.search(r'-monitor tcp:[^:]*:(\d+)', line)
        if m: return int(m[1])
    sys.exit('no emulator monitor port')

def complete(path):
    # A PPM file says its own size: "P6", width and height, then 255, then the pixels.
    if not os.path.exists(path): return False
    with open(path, 'rb') as f: m = re.match(rb'P6\s(\d+)\s(\d+)\s255\s', f.read(32))
    return bool(m) and os.path.getsize(path) >= m.end() + int(m[1]) * int(m[2]) * 3

def clean(path):
    im = Image.open(path).convert('RGB')
    if im.size == (SIZE[0] + 4, SIZE[1] + 4): im = im.crop((2, 2, SIZE[0] + 2, SIZE[1] + 2))   # basalt adds a frame
    if im.size != SIZE: raise RuntimeError(f'{P}: frame is {im.size}, expected {SIZE}')
    top = max(hi for lo, hi in im.getextrema()) or 1   # undo the dimmed backlight
    levels = (0, 85, 170, 255) if COLOR else (0, 255)
    table = [min(levels, key=lambda l: abs(l - min(255, v * 255 / top))) for v in range(256)]
    return im.point(table * 3)

class Recorder(threading.Thread):
    def __init__(self):
        super().__init__(daemon=True); self.frames = []; self.on = True; self.dir = tempfile.mkdtemp()
        self.sock = socket.create_connection(('127.0.0.1', monitor_port()), timeout=5); self.sock.recv(4096); self.sock.setblocking(False)
    def alive(self):
        if not self.is_alive(): sys.exit(f'{P}: capture thread died')
    def run(self):
        n = 0; before = None; self.dumps = 0; self.torn = 0; self.began = time.perf_counter()
        while self.on:
            t = time.perf_counter(); path = f'{self.dir}/{n}.ppm'; n += 1
            self.sock.sendall(f'screendump {path}\n'.encode())
            while not complete(path):
                if time.perf_counter() - t > 5: raise RuntimeError(f'{P}: no frame')
                time.sleep(0.002)
            try:
                while self.sock.recv(65536): pass   # discard the prompt's echo
            except BlockingIOError: pass
            im = clean(path); os.remove(path)
            # A half-redrawn screen never shows twice running, so keep only pictures that do.
            h = hashlib.md5(im.tobytes()).digest(); self.dumps += 1
            if before and before[1] == h: self.frames.append((before[0], h, im))
            elif before and (not self.frames or self.frames[-1][1] != before[1]): self.torn += 1
            before = (t, h)
            time.sleep(0.002)
    def recent(self): now = time.perf_counter(); return {h for t, h, _ in self.frames if t > now - 1.0}
    def scene(self, action=None, need_change=True, limit=30):
        """Runs an action, waits for the picture to change and for new pictures to stop coming."""
        while not self.frames: self.alive(); time.sleep(0.01)
        seen = self.recent(); start = len(self.frames)
        if action: action()
        first = last = None; i = start; end = time.perf_counter() + limit
        if not need_change: first, last = start, time.perf_counter()
        while time.perf_counter() < end:
            self.alive()
            while i < len(self.frames):
                t, h, _ = self.frames[i]
                if h not in seen: seen.add(h); last = t; first = i if first is None else first
                i += 1
            if last and time.perf_counter() - last > max(HOLD, QUIET):
                return [f for f in self.frames[first:] if f[0] <= last + HOLD]
            time.sleep(0.02)
        sys.exit(f'{P}: nothing settled')

def gif(scenes, name):
    flat = []
    for s in scenes:
        for k, (t, h, im) in enumerate(s):
            ms = (s[k + 1][0] - t) * 1000 if k + 1 < len(s) else 40
            if flat and flat[-1][0] == h: flat[-1][2] += ms
            else: flat.append([h, im, ms])
    colors = sorted({c for _, im, _ in flat for _, c in im.getcolors(256)})
    pal = Image.new('P', (1, 1)); pal.putpalette([v for c in colors for v in c] + list(colors[0]) * (256 - len(colors)))
    ims = [im.quantize(palette=pal, dither=0) for _, im, _ in flat]
    path = f'{OUT}/{P}_{name}.gif'
    ims[0].save(path, save_all=True, append_images=ims[1:], duration=[max(20, round(ms / 10) * 10) for *_, ms in flat], loop=0, optimize=False)
    print(f'{P}: {name}.gif {len(ims)} frames, {sum(f[2] for f in flat) / 1000:.1f}s, {os.path.getsize(path) // 1024} KB')

pebble('install', PBW); pebble('emu-time-format', '--format', '12h')
r = Recorder(); r.start()
def still(path, *steps):
    for step in steps: s = r.scene(step)   # let each one land before the next
    s[-1][2].save(path)

# Start from the defaults, whatever an earlier run left behind
at('19:33:00')
conf(i10007=0, i10013=1, i10014=0, i10002=0xFFFFFF, i10003=0, i10004=0xFF5500,
     s10000=0, s10005=1, s10008=0, s10009=0, s10010=0, s10011=0, s10012=0)
r.scene(need_change=False)

# 1. The classic look, ending where it starts so that it loops
if not STILLS_ONLY:
  gif([r.scene(lambda t=t: at(t)) for t in ('19:37:00', '19:52:00', '20:03:00', '19:33:00')], '1_classic')
  # 2. The text box, with a flick for the exact time
  r.scene(lambda: conf(s10008=1, i10014=1))
  scenes = [r.scene(lambda: at('19:42:00')), r.scene(lambda: pebble('emu-tap'))]
  scenes += [r.scene(), r.scene(lambda: at('19:33:00'))]
  scenes[1][-1][2].save(f'{CHECK}/flick_pm.png'); gif(scenes, '2_dialogue')
# 3-5. Stills of other settings
still(f'{OUT}/{P}_3_military.png', lambda: conf(s10008=0, i10014=0, s10011=1, i10003=0x000055, i10002=0xFFFFAA, i10004=0xFFAA00), lambda: at('19:00:00'))
still(f'{OUT}/{P}_4_ish.png', lambda: conf(s10011=0, s10010=2, i10002=0xFFFFFF, i10003=0, i10004=0xFF5500, s10000=2))
still(f'{OUT}/{P}_5_part_of_day.png', lambda: conf(s10000=0, s10010=3, s10008=1, i10014=1, s10009=2), lambda: at('16:30:00'))
if STILLS_ONLY: r.on = False; r.join(); subprocess.run(['pebble', 'kill'], capture_output=True); print(f'{P}: stills done'); sys.exit()
# Rechecks: arrow against a tail without the date, four lines in a border, half-minute grace
still(f'{CHECK}/arrow_no_date.png', lambda: conf(s10010=0, s10009=0, s10005=0), lambda: at('19:33:00'))
still(f'{CHECK}/four_lines_border.png', lambda: conf(s10011=1, s10005=1), lambda: at('22:42:00'))
if P == 'emery':
    still(f'{CHECK}/grace_103105.png', lambda: conf(s10011=0, s10012=1, s10008=0, i10014=0), lambda: at('10:31:05'))
    t0 = time.perf_counter(); s = r.scene(); s[-1][2].save(f'{CHECK}/grace_after_103130.png'); print(f'grace ended {s[0][0] - t0:.0f}s later')
r.on = False; r.join(); subprocess.run(['pebble', 'kill'], capture_output=True); print(f'{P}: done, {r.dumps / (time.perf_counter() - r.began):.0f} grabs a second, {r.torn} unconfirmed pictures dropped')
