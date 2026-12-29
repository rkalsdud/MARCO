"""Compares the frame bytes of the firmware (tests/can_frame.c, standard input) with others/MARCO.dbc."""
import pathlib, sys
import cantools

root = pathlib.Path(__file__).resolve().parents[2]
database = cantools.database.load_file(root / 'others/MARCO.dbc', encoding='utf-8')
rows = [line.split() for line in sys.stdin]

def compare(kind, name, frame_id, length, signals, speed_signal, count):
    message = database.get_message_by_name(name)
    frames = [r[1:] for r in rows if r[0] == kind]
    n = len(signals)
    assert message.frame_id == frame_id and message.length == length
    speed = message.get_signal_by_name(speed_signal)
    assert (speed.minimum, speed.maximum) == (0, max(int(r[1]) for r in frames)), f'{speed_signal} range differs'
    for r in frames:
        values, data, read = dict(zip(signals, map(int, r[:n]))), r[n], tuple(map(int, r[n + 1:]))
        assert message.encode(values).hex() == data, (values, data)
        assert message.decode(bytes.fromhex(data), decode_choices=False) == values
        assert read == tuple(values.values()), (values, read)
    assert len(frames) == count
    print(f'dbc: {count} {name} frames match')

compare('C', 'MotorCommand', 0x101, 3, ('Direction', 'TargetSpeed'), 'TargetSpeed', 3 * 321)
compare('S', 'MotorStatus', 0x201, 4, ('Direction', 'CurrentSpeed', 'ErrorFlag'), 'CurrentSpeed', 3 * 501 * 2)
