#!/usr/bin/env python3
"""Check a simulator's hardware rules and report its area.

    python3 toolkit/check_state.py build/simulator.o simulator.c

Area is every byte that can survive from one cycle to the next: all global
and static variables (.data, .bss and common symbols). Constant tables
(.rodata) are free. Ordinary local variables vanish when simulate() returns
to the loop, so they do not count.

Rules:
  * every global and static variable is defined between the
    `HARDWARE: BEGIN` and `HARDWARE: END` lines of simulator.c, which must
    compile on their own (with the file's #include lines);
  * the simulator only calls the coursework interface and printing helpers
    (no malloc, files, setjmp, raw system calls or thread-local storage).
The area (bytes in the region) has no limit: Level99 charges for it in its cost.
"""
from pathlib import Path
import re
import subprocess
import struct
import sys
import tempfile

ALLOWED_CALLS = {
    # Coursework interface.
    'next_cycle', 'request_mem_read', 'ack_mem_read', 'request_mem_write', 'ack_mem_write',
    'simulation_finished', 'simulation_error', 'not_implemented',
    # Compiler helpers and debugging output.
    'memset', 'memcpy', 'memmove', '__stack_chk_fail', '_GLOBAL_OFFSET_TABLE_',
    'printf', 'puts', 'putchar', 'fprintf', 'fputs', 'fputc', 'fflush', 'stdout', 'stderr',
    '__printf_chk', '__fprintf_chk',
    '__stack_chk_guard', '__stdoutp', '__stderrp',  # macOS compiler/libc helpers
}
STORAGE_TYPES = set('bBdDcCgGsS')  # nm symbol types for writable data


def macho_info(path):
    """Read arm64 Mach-O directly; macOS nm does not report symbol sizes."""
    data = Path(path).read_bytes()
    if data[:4] != b'\xcf\xfa\xed\xfe':
        return None
    sections, symbols, undefined, tls = [], [], [], []
    position = 32
    symtab = None
    for _ in range(struct.unpack_from('<I', data, 16)[0]):
        command, length = struct.unpack_from('<II', data, position)
        if command == 0x19:  # LC_SEGMENT_64
            count = struct.unpack_from('<I', data, position + 64)[0]
            for i in range(count):
                start = position + 72 + i * 80
                name = data[start:start + 16].split(b'\0')[0].decode()
                address, size, offset = struct.unpack_from('<QQI', data, start + 32)
                sections.append((name, address, size, offset))
                if name.startswith('__thread'):
                    tls.append(name)
        elif command == 2:  # LC_SYMTAB
            symtab = struct.unpack_from('<IIII', data, position + 8)
        position += length
    if symtab is None:
        raise ValueError('Mach-O object has no symbol table')
    offset, count, strings, string_size = symtab
    table = data[strings:strings + string_size]
    for i in range(count):
        name, kind, section, _, address = struct.unpack_from('<IBBHQ', data, offset + i * 16)
        if not name or kind & 0xe0:  # skip debug symbols
            continue
        name = table[name:table.index(b'\0', name)].decode()
        if re.fullmatch(r'ltmp\d+', name) and not kind & 1:
            continue  # assembler section labels, not C variables
        name = name[1:] if name.startswith('_') else name
        if kind & 0x0e == 0:
            if address:
                symbols.append((name, None, address))  # common storage size
            else:
                undefined.append(name)
        elif kind & 0x0e == 0x0e and section:
            symbols.append((name, section - 1, address))
    storage = {}
    for name, section, address in symbols:
        if section is None:
            storage[name] = address
            continue
        section_name, start, size, _ = sections[section]
        if section_name not in {'__data', '__bss', '__common'}:
            continue
        following = [value for _, index, value in symbols if index == section and value > address]
        storage[name] = min(following, default=start + size) - address
    raw_syscall = False
    for name, _, size, offset in sections:
        if name == '__text':
            for position in range(offset, offset + size - 3, 4):
                word = struct.unpack_from('<I', data, position)[0]
                if word & 0xffe0001f == 0xd4000001:  # AArch64 SVC
                    raw_syscall = True
    return storage, undefined, tls, raw_syscall


def tool(*command):
    return subprocess.run(command, check=True, stdout=subprocess.PIPE, text=True).stdout


def storage(path):
    """Writable data symbols of an object file: {name: size}."""
    macho = macho_info(path)
    if macho is not None:
        return macho[0]
    found = {}
    for line in tool('nm', '-S', '--defined-only', path).splitlines():
        fields = line.split()
        if len(fields) == 4 and fields[2] in STORAGE_TYPES:
            found[fields[3]] = int(fields[1], 16)
    return found


def region_storage(source, include_dirs=()):
    """Compile only the HARDWARE region (plus #include lines); return its storage."""
    text = Path(source).read_text()
    begin, end = text.find('HARDWARE: BEGIN'), text.find('HARDWARE: END')
    if begin < 0 or end < begin:
        return None, 'simulator.c must keep its HARDWARE: BEGIN and HARDWARE: END lines'
    start = text.rfind('\n', 0, begin) + 1
    stop = text.find('\n', end)
    stop = len(text) if stop < 0 else stop
    includes = [line for line in text.splitlines() if line.lstrip().startswith('#include')]
    region = '\n'.join(includes) + '\n' + text[start:stop] + '\n'
    with tempfile.TemporaryDirectory(prefix='hardware-') as temporary:
        c_file, o_file = Path(temporary) / 'hardware.c', Path(temporary) / 'hardware.o'
        c_file.write_text(region)
        flags = ['-I', str(Path(source).resolve().parent)]
        for directory in include_dirs:
            flags += ['-I', str(directory)]
        result = subprocess.run(['cc', '-std=c11', *flags, '-c', str(c_file), '-o', str(o_file)],
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if result.returncode:
            return None, ('the HARDWARE region must compile on its own; define the types it '
                          'uses inside it:\n' + result.stdout.strip())
        return storage(str(o_file)), None


def check(path, source=None, simulator_object=None, include_dirs=()):
    """Return (area, problems). `source` enables the HARDWARE region check;
    `simulator_object` is the object compiled from it (default: `path`)."""
    problems = []
    macho = macho_info(path)
    if macho is not None:
        _, undefined, tls, raw_syscall = macho
    else:
        tls = [name for name, _ in re.findall(r'^\s*\d+\s+(\S+)\s+([0-9a-f]+)\s', tool('objdump', '-h', path), re.M)
               if name.startswith(('.tdata', '.tbss'))]
        undefined = [line.split()[-1].split('@')[0] for line in tool('nm', '-u', path).splitlines()]
        raw_syscall = bool(re.search(r'\bsyscall\b|\bint\s+\$0x80\b', tool('objdump', '-d', path)))
    for name in tls:
        problems.append(f'thread-local storage is not allowed ({name})')
    area = sum(storage(path).values())
    for name in undefined:
        if name not in ALLOWED_CALLS:
            problems.append(f'calling {name}() is not allowed')
    if raw_syscall:
        problems.append('raw system calls are not allowed')
    if source is not None:
        allowed, error = region_storage(source, include_dirs)
        if error:
            problems.append(error)
        else:
            for name, size in sorted(storage(simulator_object or path).items()):
                if '.' in name:
                    problems.append(f'static variable `{name.split(".")[0]}` inside a function: '
                                    'define it in the HARDWARE region instead')
                elif allowed.get(name) != size:
                    problems.append(f'variable `{name}` is defined outside the HARDWARE region')
    return area, problems


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit('usage: python3 toolkit/check_state.py build/simulator.o [simulator.c]')
    area, problems = check(sys.argv[1], sys.argv[2] if len(sys.argv) == 3 else None,
                           include_dirs=(Path(__file__).resolve().parent,))
    print(f'Area: {area} bytes of hardware (area matters only for Level99)')
    for problem in problems:
        print('HARDWARE CHECK FAILED: ' + problem)
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
