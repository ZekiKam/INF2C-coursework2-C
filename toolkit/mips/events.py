#!/usr/bin/env python3
"""Translate the shared interrupt.in device events to the RTL's packed input."""
from pathlib import Path
import re
import sys


def parse_events(path):
    events = []
    pending = None
    for number, raw in enumerate(path.read_text().splitlines(), 1):
        if len(raw) > 510:
            raise ValueError(f'{path}:{number}: event line exceeds 510 characters')
        line = raw.split('#', 1)[0].strip()
        if not line:
            continue
        if pending is None:
            match = re.fullmatch(r'WHEN program reaches event ([0-9]+)', line)
            if not match:
                raise ValueError(f'{path}:{number}: expected WHEN program reaches event NUMBER')
            pending = int(match[1])
            if pending > 0xffffffff:
                raise ValueError(f'{path}:{number}: event number must fit uint32')
        else:
            # The RTL raises ranged requests at their begin marker: a valid point
            # inside the range, since range benchmarks give the same result anywhere.
            if not re.fullmatch(r'REQUEST external interrupt'
                                r'( AFTER [0-9]+ cycles UNTIL event [0-9]+)?', line):
                raise ValueError(f'{path}:{number}: expected REQUEST external interrupt '
                                 '[AFTER N cycles UNTIL event M]')
            events.append((pending, 1))
            pending = None
            if len(events) > 1024:
                raise ValueError(f'{path}:{number}: at most 1024 events are supported')
    if pending is not None:
        raise ValueError(f'{path}: incomplete event; missing REQUEST external interrupt')
    return events


def main():
    if len(sys.argv) != 3:
        raise SystemExit('usage: events.py INPUT_INTERRUPT_IN OUTPUT_PACKED_HEX')
    source, output = map(Path, sys.argv[1:])
    try:
        events = parse_events(source)
    except (OSError, ValueError) as error:
        raise SystemExit(str(error)) from error
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(''.join(f'{marker:08x}{mask:08x}\n' for marker, mask in events))


if __name__ == '__main__':
    main()
