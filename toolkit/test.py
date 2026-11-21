#!/usr/bin/env python3
"""Public correctness checks; cycles and area are reported, not graded, in Levels0-4."""
from pathlib import Path
import json
import math
import os
import re
import subprocess
import sys

tools = Path(__file__).resolve().parent
root = tools.parent


def level99_estimate(results, check_output):
    """Print the Level99 mark the marking tool would give on the published seeds."""
    names = [n for n in results if n.startswith('Level99/')]
    if not names:
        return
    baseline = root / 'benchmarks/Level99/baseline.json'
    if not baseline.is_file():
        return  # no baseline to compare with: skip the estimate
    config = json.loads(baseline.read_text())
    if len(names) < len(config['cycles']):
        print('Level99 estimate: run `make test=level99` to see your Level99 mark.')
        return
    area = int(re.search(r'Area: (\d+) bytes', check_output)[1])
    def factor(bytes_):  # area cost: linear while small, cubic beyond a few KB
        return 1 + bytes_ / config['area_unit'] + (bytes_ / config['area_cubic_unit']) ** 3
    ratios = []
    for name in names:
        cycles = results[name]
        base = config['cycles'][name.split('/', 1)[1]] * factor(config['baseline_area'])
        ratios.append(base / (cycles * factor(area)) if cycles else config['failed_ratio'])
    speedup = math.exp(sum(map(math.log, ratios)) / len(ratios))
    mark = min(30.0, max(0.0, 10 * math.log10(speedup)))
    wrong = sum(results[n] is None for n in names)
    print(f'\nLevel99 estimate on the published seeds: area {area} bytes, speedup {speedup:.2f}x, '
          f'{wrong} wrong benchmark(s) counted as {config["failed_ratio"]}x, mark {mark:.1f} / 30.')
    if 'HARDWARE CHECK FAILED' in check_output:
        print('  The hardware check failed, so the Level99 mark would be 0.')
    levels = [n for n in results if not n.startswith(('Level0/', 'Level99/'))]
    if len(levels) < 40:
        print('  The Level99 mark also needs every Level 1-4 benchmark to pass: check them with `make test`.')
    elif any(results[n] is None for n in levels):
        print('  Not every Level 1-4 benchmark passes, so the Level99 mark would be 0.')
    print('  Marking uses other seeds and unpublished Level 1-4 benchmarks, so your final mark may differ.')

if len(sys.argv) < 2 or sys.argv[1] != '--run-case':
    selector = sys.argv[1].strip().strip('/') if len(sys.argv) > 1 else ''
    paths = sorted((root / 'benchmarks').glob('Level*/*/program.c'),
                   key=lambda p: (int(p.parent.parent.name[5:]), p.parent.name))
    if selector:
        parts = selector.lower().split('/')
        if len(parts) > 2 or not re.fullmatch(r'level[0-9]+', parts[0]):
            raise SystemExit('Use a selector such as level2 or level1/04.')
        paths = [p for p in paths if p.parent.parent.name.lower() == parts[0]]
        if len(parts) == 2:
            case_id = parts[1]
            paths = [p for p in paths if p.parent.name.lower() == case_id
                     or (case_id.isdigit() and int(p.parent.name.split('_')[0]) == int(case_id))]
            if len(paths) > 1:
                raise SystemExit('Ambiguous benchmark number: ' + selector)
    if not paths:
        raise SystemExit('No benchmarks found for ' + (selector or 'this directory'))
    # Report the hardware check, then run the benchmarks either way.
    check = subprocess.run([sys.executable, str(tools / 'check_state.py'), str(root / 'build/simulator.o'),
                            str(root / 'simulator.c')], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    print(check.stdout, end='', flush=True)
    passed = 0
    results = {}  # benchmark name -> cycles if it passed, else None
    for path in paths:
        name = str(path.parent.relative_to(root / 'benchmarks'))
        results[name] = None
        try:
            run = subprocess.run([os.environ.get('MAKE', 'make'), '--no-print-directory', '-s', 'run-test', 'CASE=' + name],
                                 cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                 text=True, timeout=1800)
            ok = run.returncode == 0
            print(('PASS ' if ok else 'FAIL ') + name, flush=True)
            if not ok or len(paths) == 1:
                for line in run.stdout.splitlines():
                    if not line.startswith('make'):  # make's own "Error 1" lines add nothing
                        print(line, flush=True)
            else:
                for line in run.stdout.splitlines():
                    if line.startswith('Cycles:'):
                        print('  ' + line, flush=True)
            passed += int(ok)
            if ok:
                found = re.search(r'^Cycles: (\d+)', run.stdout, re.M)
                results[name] = int(found[1]) if found else None
        except subprocess.TimeoutExpired:
            print('FAIL ' + name + ': timed out', flush=True)
    print(f'\n{passed}/{len(paths)} benchmarks passed; {len(paths) - passed} failed.', flush=True)
    level99_estimate(results, check.stdout)
    sys.exit(0 if passed == len(paths) else 1)

case = (root / 'benchmarks' / sys.argv[2]).resolve()
exe = root / 'build/main'

def fail(message):
    raise SystemExit('FAIL: ' + message)

if not (case / 'mem_in.hex').exists():
    fail('missing mem_in.hex; run make compile CASE=' + str(case.relative_to(root / 'benchmarks')))
events = case / 'interrupt.in'
ranged = events.exists() and 'UNTIL event' in events.read_text()
reference = case / 'correct_out.hex'
if not reference.exists():
    fail('this test has no supplied correct_out.hex')
expected = bytes.fromhex(reference.read_text())

def program_info():
    """Instructions and variables of this benchmark, from the compiled program."""
    try:
        info = json.loads((case / 'build' / 'program.json').read_text())
    except (OSError, ValueError):
        return {}, []
    names = {i['address'] & 0x1fffffff: i['instruction'] for i in info.get('instructions', [])}
    symbols = sorted((a & 0x1fffffff, n) for n, a in info.get('symbols', {}).items()
                     if not n.startswith('_') and not n.endswith('.c'))
    return names, symbols

REASONS = {1: 'unsupported instruction', 2: 'unsupported interrupt',
           3: 'a branch or jump inside a delay slot', 4: 'cycle counter overflow',
           5: 'invalid memory access', 6: 'arithmetic error (for example overflow)'}

HINTS = [
    ('Simulation exceeded', 'Your simulator never finished. Usually a state never sets next_state, so the '
     'CPU is stuck in it, or a branch or jump sends the pc to the wrong place and the program loops.'),
    ('Invalid memory', 'Your simulator asked memory for an address outside the program image or an '
     'unaligned one: check the address computed for this load, store or fetch (and the pc after a jump).'),
    ('without a matching request', 'An ack_mem_read/ack_mem_write had no request for the same address: '
     'call request_... first, with the same address.'),
    ('simulate() returned', 'simulate() returned before the program wrote its completion flag; '
     'do not leave the provided clock loop.'),
]

def explain_error(output):
    """Turn the framework's error line into a hint that names the instruction."""
    for needle, hint in HINTS:
        if needle in output:
            print(hint)
    match = re.search(r'Simulator error (\d+) at PC=([0-9a-f]{8}) instruction=([0-9a-f]{8})', output)
    if not match:
        return
    reason, pc, word = int(match[1]), int(match[2], 16), int(match[3], 16)
    name = program_info()[0].get(pc & 0x1fffffff)
    what = f'`{name}` ' if name else ''
    print(f'Your simulator stopped at PC 0x{pc:08x} on instruction {what}(0x{word:08x}): '
          f'{REASONS.get(reason, "error " + str(reason))}.')
    if reason == 1 and name:
        print(f'  Next step: add `{name}` to decode() and execute() in simulator.c. '
              f'You can find it in this benchmark\'s program.s.')

def describe_differences(actual, expected):
    """Show the first few memory words that differ, named by program variable."""
    symbols = program_info()[1]
    stack = len(expected) - 0x400 if len(expected) == 0x1000 else len(expected) - 0x4000
    shown = 0
    for offset in range(0, min(len(actual), len(expected)), 4):
        got, want = actual[offset:offset + 4], expected[offset:offset + 4]
        if got == want:
            continue
        address = 0x1fc00000 + offset
        owner = [(a, n) for a, n in symbols if a <= address]
        if offset >= stack:
            where = 'stack'
        elif owner:
            where = owner[-1][1] + (f' + {address - owner[-1][0]}' if address != owner[-1][0] else '')
        else:
            where = 'program code or startup'
        g, w = int.from_bytes(got, 'little'), int.from_bytes(want, 'little')
        print(f'  address 0x{0xbfc00000 + offset:08x} ({where}): expected 0x{w:08x} ({w if w < 2**31 else w - 2**32}),'
              f' got 0x{g:08x} ({g if g < 2**31 else g - 2**32})')
        shown += 1
        if shown == 5:
            print('  ...')
            break

def live(image):
    # A ranged interrupt may land anywhere in its range; what it leaves in the
    # stack area depends on where, so that area is not compared.
    if not ranged:
        return image
    return image[:0xc00] + bytes(0x400) + image[0x1000:]

# A ranged case must give the same memory wherever the interrupt lands, so it
# is run with several landing points (delays after the start of the range).
delays = [None, '0', '37', '211', '997', '3001', '9973', '30011', 'end'] if ranged else [None]
for delay in delays:
    env = dict(os.environ)
    if delay is not None:
        env['COURSEWORK_IRQ_DELAY'] = delay
    run = subprocess.run([str(exe), str(case)], input=b'', env=env,
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=900)
    output = run.stdout.decode(errors='replace')
    where = '' if delay is None else f' (interrupt delay {delay})'
    if delay is None or run.returncode:
        print(output, end='')
    if run.returncode:
        explain_error(output)
        fail(f'simulator stopped early{where}')
    actual = bytes.fromhex((case / 'software_mem_out.hex').read_text())
    if live(actual) != live(expected):
        position = next((i for i, (a, b) in enumerate(zip(live(actual), live(expected))) if a != b),
                        min(len(actual), len(expected)))
        print(f'Final memory differs from correct_out.hex{where}:')
        describe_differences(live(actual), live(expected))
        fail(f'memory differs at image byte 0x{position:x}{where}')
print('PASS: memory matches correct_out.hex' + (f' at {len(delays)} interrupt landing points' if ranged else ''))
