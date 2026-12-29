"""Period and high width of the PA8 probe from a PulseView .sr capture, next to the serial log.
Usage: python3 analyze_timing.py CAPTURE.sr LOG CHANNEL(0-7)"""
import collections, re, sys, zipfile

z = zipfile.ZipFile(sys.argv[1])
meta = z.read('metadata').decode()
value, unit = re.search(r'samplerate=([\d.]+) ?([kMG]?)Hz', meta).groups()
rate = float(value) * {'': 1, 'k': 1e3, 'M': 1e6, 'G': 1e9}[unit]
size = int(re.search(r'unitsize=(\d+)', meta).group(1))
names = sorted((n for n in z.namelist() if n.startswith('logic-1')), key=lambda n: [int(x) for x in re.findall(r'\d+', n)])
data = b''.join(z.read(n) for n in names)[::size]
bit = 1 << int(sys.argv[3])
line = data.translate(bytes(1 if b & bit else 0 for b in range(256)))

edges, at, level = [], 0, line[0]
while (at := line.find(1 - level, at)) != -1:
    level = 1 - level
    edges.append((at, level))
print(f'{len(line) / rate:.2f} s at {rate / 1e6:g} MHz, {len(edges)} edges')
pulses = [(a[0], b[0]) for a, b in zip(edges, edges[1:]) if a[1] == 1]
width = [(b - a) / rate * 1e6 for a, b in pulses]
gap = [(q[0] - p[0]) / rate * 1e3 for p, q in zip(pulses, pulses[1:])]

long = [i for i, w in enumerate(width) if w > 100]
if not long:
    sys.exit('no delayed PWM write in the capture')
kind = ['P' if i % 10 == long[0] % 10 else 'S' if i % 10 == (long[0] + 4) % 10 else 'N' for i in range(len(pulses))]
print('capture  high width (us)')
for k in 'NPS':
    w = [x for x, y in zip(width, kind) if y == k]
    print(f'  {k} {len(w):4}  {min(w):8.2f} to {max(w):8.2f}')
late = [g for g, y in zip(gap, kind[1:]) if y == 'S']
after = [g for g, y in zip(gap, kind) if y == 'S']
rest = [g for g, a, b in zip(gap, kind, kind[1:]) if 'S' not in (a, b)]
print(f'capture  interval (ms): normal {min(rest):.4f} to {max(rest):.4f}, before S {min(late):.4f} to {max(late):.4f}, after S {min(after):.4f} to {max(after):.4f}')

log = collections.defaultdict(list)
for m in re.finditer(r'^(\d+),([NPS]),(\d+),(-?\d+),(\d+)\s*$', open(sys.argv[2], encoding='utf-8', errors='replace').read(), re.M):
    log[m[2]].append((int(m[3]), int(m[4]), int(m[5])))
for k in 'NPS':
    v = log[k]
    print(f'log      {k} {len(v):4}  save {min(x[0] for x in v)} to {max(x[0] for x in v)} us, pwm {min(x[1] for x in v)} to {max(x[1] for x in v)} us, missed {v[-1][2]}')
