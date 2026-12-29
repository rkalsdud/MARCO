"""Compares the MotorCommand bytes of the firmware (tests/can_frame.c, standard input) with others/MARCO.dbc."""
import pathlib, sys
import cantools

root = pathlib.Path(__file__).resolve().parents[2]
message = cantools.database.load_file(root / 'others/MARCO.dbc', encoding='utf-8').get_message_by_name('MotorCommand')
speed = message.get_signal_by_name('TargetSpeed')
rows = [line.split() for line in sys.stdin]
assert message.frame_id == 0x101 and message.length == 3
assert (speed.minimum, speed.maximum) == (0, max(int(r[1]) for r in rows)), 'range differs from MAX_TARGET_PULSES'
for direction, target, data, read_direction, read_target in rows:
    values = {'Direction': int(direction), 'TargetSpeed': int(target)}
    assert message.encode(values).hex() == data, (values, data)
    assert message.decode(bytes.fromhex(data), decode_choices=False) == values
    assert (read_direction, read_target) == (direction, target)
assert len(rows) == 3 * 321
print(f'dbc: {len(rows)} MotorCommand frames match')
