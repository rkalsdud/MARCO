"""Pass criteria 1 to 7 of task 14 for a Phase1_StepTest() log or a phase3 COMMAND_SEQUENCE log.
A phase3 log also has a stop, a restart at 320 and a stop at the end. Since task 17 reverse at 100 and 320
follows, and every MotorStatus must carry the direction and measured speed of the control line before it.
Usage: python3 judge_step.py STEP_LOG MEASURE_LOG"""
import itertools, re, sys

text = open(sys.argv[1], encoding='utf-8', errors='replace').read()
text = text[max(text.rfind('MAX_BEFORE'), 0):] # lines before it are left over from the run before the reset
rows = [tuple(map(int, m)) for m in re.findall(r'^(\d+),(-?\d+),(-?\d+),(\d+),(\d+),(-?\d+),(\d+)\s*$', text, re.M)]
maximum = {k: int(v) / 2 for k, v in re.findall(r'(MAX_BEFORE|MAX_AFTER),999,(\d+)', text)}
if len(rows) < 1200 or len(maximum) != 2:
    sys.exit(f'incomplete log: {len(rows)} lines, {maximum}')

points = {}
for d, v in re.findall(r'^(?:UP|DOWN),(\d+),(\d+)', open(sys.argv[2], encoding='utf-8', errors='replace').read(), re.M):
    points.setdefault(int(d), []).append(int(v) / 2)
curve = sorted((sum(v) / len(v), d) for d, v in points.items() if d >= 140)

def open_loop_duty(speed):
    for (v0, d0), (v1, d1) in zip(curve, curve[1:]):
        if v0 <= speed <= v1:
            return d0 + (d1 - d0) * (speed - v0) / (v1 - v0)

failed = []
def check(ok, text):
    if not ok: failed.append(text)
    return '' if ok else ' FAIL'

print('round  target      over  within 15  mean error  mean duty (open loop)')
sections = [list(g) for _, g in itertools.groupby(rows, key=lambda x: x[1])]
plan = [0, 100, 0, 320, 100] * 3
reverse = [100, 0, 320, 0]
if [s[0][1] for s in sections] not in (plan, plan + [0, 320, 0], plan + [0, 320, 0] + reverse):
    sys.exit(f'unexpected targets: {[(s[0][1], len(s)) for s in sections]}')
i, previous = 0, 0
for r in range(1, 4):
    for target in plan[:5]:
        s = sections[i]; i += 1
        check(len(s) >= (49 if target == 0 else 99), f'round {r} target {target} only {len(s)} periods')
        name = f'round {r} {previous}->{target}'
        if target == 0:
            moving = max((k + 1 for k, x in enumerate(s) if x[2]), default=0) / 10
            duty = max(x[3] for x in s)
            print(f'{r:5}  {previous:3} -> 0    stopped after {moving:.1f} s, largest duty {duty}' + check(duty == 0 and moving <= 2, name + ' stop'))
        else:
            sign = 1 if target > previous else -1
            over = max(0, max(sign * (x[2] - target) for x in s))
            settle = max((k + 1 for k, x in enumerate(s) if abs(x[2] - target) > 15), default=0) / 10
            error = sum(x[2] for x in s[-50:]) / 50 - target
            duty = sum(x[3] for x in s[-50:]) / 50
            expected = open_loop_duty(target)
            print(f'{r:5}  {previous:3} -> {target:3}  {over:4}{check(over <= 32, name + " over")}  {settle:6.1f} s{check(settle <= 5, name + " settle")}'
                  f'  {error:+9.1f}{check(abs(error) <= 5, name + " error")}  {duty:7.1f} ({expected:.1f}, {(duty / expected - 1) * 100:+.1f} %)'
                  + check(abs(duty / expected - 1) <= 0.10, name + ' duty'))
        previous = target

if len(sections) > 15:
    stop, restart, end = sections[15:18]
    moving = max((k + 1 for k, x in enumerate(stop) if x[2]), default=0) / 10
    print(f'stop    stopped after {moving:.1f} s, largest duty {max(x[3] for x in stop)}' + check(moving <= 2 and not any(x[3] for x in stop), 'stop'))
    first = [sections[k][0][3] for k in (3, 8, 13)]
    print(f'restart first duty {restart[0][3]}, first duty of the 0 -> 320 steps {first}' + check(abs(restart[0][3] - max(first)) <= 5, 'restart'))
    check(not any(x[3] for x in end), 'final stop')

for k, target in enumerate(reverse if len(sections) > 18 else []):
    s, name = sections[18 + k], f'reverse {target}'
    if target == 0:
        moving = max((k + 1 for k, x in enumerate(s) if x[2]), default=0) / 10
        print(f'reverse -> 0    stopped after {moving:.1f} s' + check(moving <= 2 and not any(x[3] for x in s), 'reverse stop'))
    else:
        settle = max((k + 1 for k, x in enumerate(s) if abs(x[2] - target) > 15), default=0) / 10
        over, error = max(0, max(x[2] - target for x in s)), sum(x[2] for x in s[-50:]) / 50 - target
        duty = sum(x[3] for x in s[-50:]) / 50
        print(f'reverse -> {target:3}  over {over}, within 15 after {settle:.1f} s, mean error {error:+.1f}, mean duty {duty:.1f} '
              f'(forward open loop {open_loop_duty(target):.1f})' + check(len(s) >= 99 and settle <= 4 and abs(error) <= 5, name))

# The command that a control line used is the last one printed before that line.
command, used, line, frames, wrong, seen = 0, 0, None, 0, [], set()
for text_line in text.splitlines():
    if m := re.match(r'MotorCommand: dir=(\d+)', text_line): command = int(m[1])
    elif m := re.match(r'(\d+),(-?\d+),(-?\d+),\d+,', text_line): line, used = m, command
    elif text_line.startswith('MotorStatus:'):
        frames += 1
        m = re.match(r'MotorStatus: dir=(\d+) speed=(\d+) err=0\s*$', text_line)
        if not m or not line or (int(m[1]), int(m[2])) != (used, int(line[3])): wrong.append((line and line[1], text_line))
        elif int(line[2]) or used == 0: seen.add(used)
if len(sections) > 18:
    print(f'MotorStatus {frames} frames, {len(wrong)} wrong {wrong[:3]}, directions seen {sorted(seen)}'
          + check(frames == 85 and not wrong and seen == {0, 1, 2}, 'MotorStatus'))
save, pwm, missed = max(x[4] for x in rows), max(x[5] for x in rows), rows[-1][6]
print(f'missed {missed}, save delay max {save} us, save to PWM max {pwm} us' + check(missed == 0 and save <= 1000 and 0 <= min(x[5] for x in rows) and pwm <= 10000, 'timing'))
a, b = maximum['MAX_BEFORE'], maximum['MAX_AFTER']
print(f'maximum speed {a:.1f} -> {b:.1f} pulse/s ({(b / a - 1) * 100:+.1f} %)' + check(380 <= a <= 460 and abs(b / a - 1) <= 0.05, 'maximum speed'))
print('PASS (criteria 1-7)' if not failed else 'FAILED: ' + ', '.join(failed))
sys.exit(bool(failed))
