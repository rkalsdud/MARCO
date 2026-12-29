"""Time constant and duty-speed curve from a Phase1_Measure() serial log.
Usage: python3 analyze_measure.py LOG"""
import re, statistics, sys

lines = [l.strip() for l in open(sys.argv[1], encoding='utf-8', errors='replace')]
maximum, curve, tau = {}, {'UP': {}, 'DOWN': {}}, []
i = 0
while i < len(lines):
    f = lines[i].split(',')
    if f[0] in ('MAX_BEFORE', 'MAX_AFTER'):
        maximum[f[0]] = int(f[2]) / 2
    elif f[0] in curve:
        curve[f[0]][int(f[1])] = int(f[2]) / 2
    elif f[0] == 'TAU':
        rows = [int(x) for l in lines[i + 1:i + 21] for x in l.split()]
        if len(rows) != 400:
            sys.exit(f'line {i + 1}: {len(rows)} samples instead of 400')
        tau.append((int(f[1]), int(f[2]), int(f[3]), rows))
        i += 20
    i += 1
if len(tau) != 9 or len(maximum) != 2 or len(curve['UP']) != 14 or len(curve['DOWN']) != 14:
    sys.exit(f'incomplete log: {len(tau)} steps, {maximum}, {len(curve["UP"])}/{len(curve["DOWN"])} curve points')

a, b = maximum['MAX_BEFORE'], maximum['MAX_AFTER']
print(f'maximum speed: before {a:.1f}, after {b:.1f} pulse/s ({(b / a - 1) * 100:+.1f} %)')

print('\nround  step        final  halves differ  tau')
previous, rising = 0.0, []
for r, start, end, p in tau:
    final = p[399] - p[199]                     # pulses in the last second
    halves = abs((p[399] - p[299]) - (p[299] - p[199]))
    ok = final < 100 or halves <= max(0.02 * final / 2, 1)  # 1 pulse is the resolution
    v0 = 0.0 if start == 0 else previous
    t = (final * 1.0 - p[199]) / (final - v0) if final != v0 else float('nan')
    print(f'{r:5}  {start:3} -> {end:3}  {final:5}  {halves:4} pulses {"" if ok else "DISCARD"}  {t * 1000:6.0f} ms')
    if (start, end) == (0, 800) and ok:
        rising.append(t)
    previous = final
if rising:
    print(f'tau for the gains (median of {len(rising)} runs, 0 -> 800): {statistics.median(rising) * 1000:.0f} ms')

print('\nduty    up  down  mean  difference')
mean = {}
for d in sorted(curve['UP']):
    u, w = curve['UP'][d], curve['DOWN'][d]
    mean[d] = (u + w) / 2
    diff = abs(u - w) / mean[d] * 100 if mean[d] else 0
    print(f'{d:4} {u:6.1f} {w:6.1f} {mean[d]:6.1f} {diff:5.1f} %{"  REPEAT" if d >= 280 and diff > 5 else ""}')
print(f'K between duty 280 and 999: {(mean[999] - mean[280]) / 719:.3f} pulse/s per duty')
running = [v for v in curve['DOWN'].values() if v > 0]
print(f'slowest speed that kept running on the way down: {min(running):.1f} pulse/s')
