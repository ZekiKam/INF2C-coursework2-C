#!/usr/bin/env python3
"""Build a small C benchmark using the supplied GCC and bare-metal support."""

import hashlib
import os
import json
import re
from pathlib import Path
import subprocess
import sys
import tempfile
from annotations import translate, parse_entries
from image_audit import helper_directory, inspect_image

tools = Path(__file__).resolve().parent
source = Path(sys.argv[1]).resolve()
case = source.parent
helpers = helper_directory(case)
handler = case / 'interrupt.c'
translated, handlers, event_text = translate(source.read_text(), source)
has_interrupt = bool(handlers)
level = next((int(match.group(1)) for parent in case.parents
              if (match := re.fullmatch(r'Level(\d+)', parent.name))), None)
foundation = level in (0, 1, 2, 3)
# Level99 race programs use a 64 KB image; everything else 4 KB.
race = level == 99 and not has_interrupt
image_size = 65536 if race else 4096
if foundation and has_interrupt:
    raise SystemExit('External interrupt annotations start at Level4')
if has_interrupt and not handler.is_file():
    raise SystemExit(f'{source}: interrupt annotations require interrupt.c')
entries = parse_entries(handler.read_text(), handler) if handler.is_file() else {}
for entry in handlers:
    if entry not in entries:
        raise SystemExit(f'{handler}: missing @entry {entry}')
prefix = os.environ.get('CROSS_COMPILE', str(
    tools.parent / 'toolchains/mips32el--musl--stable-2025.08-1/bin/mipsel-buildroot-linux-musl-'))
flags = ['-march=mips32', '-mabi=32', '-mno-branch-likely', '-EL', '-msoft-float', '-mno-abicalls',
         '-fno-pic', '-fno-pie', '-G0', '-ffreestanding', '-fno-stack-protector',
         '-fno-builtin', '-fno-zero-initialized-in-bss', '-ffunction-sections', '-fno-asynchronous-unwind-tables',
         '-fno-unwind-tables', '-I' + str(helpers), '-I' + str(case), '-O0']
if has_interrupt:
    flags += ['-fdata-sections']
if foundation:
    # Keep arithmetic at -O0, but avoid a frame-pointer copy in every function.
    flags += ['-fomit-frame-pointer']
    # Inline only the entry boundary. The benchmark remains ordinary C;
    # its real instructions perform all computation and the completion store.
    translated = (
        'static inline __attribute__((always_inline)) int __coursework_main(void);\n'
        '#define main __coursework_main\n' + translated +
        '\n#undef main\n'
        'extern volatile unsigned int __coursework_done;\n'
        'void __coursework_stop(void) __attribute__((noreturn));\n'
        'void __coursework_entry(void)\n{\n'
        '    (void)__coursework_main();\n'
        '    __coursework_done = 1;\n'
        '    __coursework_stop();\n}\n')

# Always compile in a fresh directory; no previously generated object or ELF is used.
with tempfile.TemporaryDirectory(prefix='openmips-c-build-') as temporary:
    build = Path(temporary)
    asm = build / 'program.s'
    obj = build / 'program.o'
    start = build / 'start.o'
    helper = build / 'helper.o'
    elf = build / 'program.elf'
    binary = build / 'program.bin'
    extra_objects = []
    translated_source = build / 'program.c'
    translated_source.write_text(translated)
    subprocess.run([prefix + 'gcc', *flags, '-std=c11', '-Wall', '-Wextra', '-Werror',
                    '-S', str(translated_source), '-o', str(asm)], check=True)
    startup = tools / ('foundation_start.s' if foundation else
                       'interrupt_start.s' if has_interrupt else
                       'race_start.s' if race else 'start.s')
    if has_interrupt:
        startup_text = startup.read_text().replace('0x0401', f'0x{(((1 << len(handlers)) - 1) << 10) | 1:04x}')
        startup = build / 'start.s'
        startup.write_text(startup_text)
    for src, output in ((asm, obj), (startup, start), (helpers / 'helper.c', helper)):
        subprocess.run([prefix + 'gcc', *flags, '-c', str(src), '-o', str(output)], check=True)
    if has_interrupt:
        subprocess.run([prefix + 'gcc', *flags, '-std=c11', '-Wall', '-Wextra', '-Werror',
                        '-S', str(handler), '-o', str(build / 'interrupt.s')], check=True)
        entry_source = build / 'interrupt_entry.s'
        entry_text = (tools / 'interrupt_entry.s').read_text()
        entry_text = entry_text.replace('interrupt_entry', handlers[0])
        entry_text = entry_text.replace('    jal __coursework_interrupt_dispatch\n    nop',
            f'    # @call {entries[handlers[0]]}\n    jal {entries[handlers[0]]}\n    nop\n'
            '    # Clear the external device request before restoring the saved context.\n'
            '    addiu $a0, $zero, 1\n    jal acknowledge_interrupt\n    nop')
        entry_source.write_text('# Generated from interrupt.c entry annotations.\n' + entry_text)
        for src in (build / 'interrupt.s', entry_source, tools / 'interrupt_helpers.c'):
            output = build / (src.stem + '.o')
            subprocess.run([prefix + 'gcc', *flags, '-c', str(src), '-o', str(output)], check=True)
            extra_objects.append(str(output))
    linker = tools / ('foundation.ld' if foundation else
                      'interrupt.ld' if has_interrupt else
                      'race.ld' if race else 'link.ld')
    subprocess.run([prefix + 'gcc', *flags, '-nostdlib', '-static', '-no-pie',
                    '-Wl,--build-id=none,--gc-sections', '-Wl,-T,' + str(linker),
                    str(start), str(obj), str(helper), *extra_objects, '-o', str(elf)], check=True)
    metadata = inspect_image(elf, case)
    subprocess.run([prefix + 'objcopy', '-O', 'binary', str(elf), str(binary)], check=True)
    data = binary.read_bytes()
    if len(data) > image_size:
        raise SystemExit(f'Binary exceeds the {image_size}-byte image')
    source.with_suffix('.s').write_bytes(asm.read_bytes())
    if has_interrupt:
        handler.with_suffix('.s').write_bytes((build / 'interrupt.s').read_bytes())
        (case / 'interrupt_entry.s').write_bytes(entry_source.read_bytes())
    (case / 'build').mkdir(exist_ok=True)
    (case / 'build/program.json').write_text(json.dumps(metadata, indent=2) + '\n')
    event_lines = ['# Each event fires once, counted from the cycle the marker store completes.\n']
    if handlers:
        event_lines += [
            '# AFTER N cycles: the request is raised N cycles after the marker.\n',
            '# UNTIL event M: raised no later than the end marker M (an interrupt range).\n',
            '# When the CPU accepts the request, it saves the return PC in EPC\n',
            '# and jumps to the fixed interrupt entry at 0xbfc00380.\n',
            f'# Entry {handlers[0]} saves context and calls {entries[handlers[0]]}().\n',
            '# The entry restores context and executes ERET to return via EPC.\n',
        ]
    for event in event_text:
        if event['mask'] != 1:
            raise SystemExit('This event format supports only the first external interrupt line')
        request = 'REQUEST external interrupt'
        if event['until'] is not None:
            # Deterministic, not random: the same benchmark always gets the same delay.
            digest = hashlib.sha256(f'{case.name}:{event["marker"]}'.encode()).digest()
            delay = int.from_bytes(digest[:4], 'little') % 2000
            request += f' AFTER {delay} cycles UNTIL event {event["until"]}'
        event_lines.append(f'\nWHEN program reaches event {event["marker"]}\n{request}\n')
    (case / 'interrupt.in').write_text(''.join(event_lines))
    (case / 'mem_in.hex').write_text(''.join(f'{b:02x}\n' for b in data.ljust(image_size, b'\0')))
