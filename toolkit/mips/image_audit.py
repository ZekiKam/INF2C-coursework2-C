"""Inspect final ELF machine code; reject instructions outside a level's scope."""
import json
import re
import struct
from pathlib import Path


def helper_directory(case):
    for parent in (case, *case.parents):
        if (parent / 'helper.c').is_file() and (parent / 'helper.h').is_file():
            return parent
    raise ValueError(f'{case}: cannot locate shared helper.c and helper.h')


def instruction_name(word, level=None):
    op, fn, rt = word >> 26, word & 63, (word >> 16) & 31
    if op == 0:
        return {0:'sll',2:'srl',3:'sra',4:'sllv',6:'srlv',7:'srav',8:'jr',9:'jalr',10:'movz',11:'movn',
                16:'mfhi',17:'mthi',18:'mflo',19:'mtlo',24:'mult',25:'multu',26:'div',27:'divu',
                32:'add',33:'addu',34:'sub',35:'subu',36:'and',37:'or',38:'xor',39:'nor',42:'slt',43:'sltu'}.get(fn)
    if op == 1:
        return {0:'bltz',1:'bgez'}.get(rt)
    if op == 16:
        if word == 0x42000018:
            return 'eret'
        if word & 0x7ff or ((word >> 11) & 31) not in ({9, 11, 12, 13, 14, 16} if level == 99 else {12, 13, 14, 16}):
            return None
        return {0:'mfc0',4:'mtc0'}.get((word >> 21) & 31)
    if op == 28:
        return {2:'mul',32:'clz',33:'clo'}.get(fn)
    return {2:'j',3:'jal',4:'beq',5:'bne',6:'blez',7:'bgtz',8:'addi',9:'addiu',10:'slti',11:'sltiu',12:'andi',13:'ori',14:'xori',15:'lui',32:'lb',33:'lh',35:'lw',36:'lbu',37:'lhu',40:'sb',41:'sh',43:'sw'}.get(op)


def inspect_image(elf_path, case):
    data = elf_path.read_bytes()
    if data[:6] != b'\x7fELF\x01\x01':
        raise ValueError('Expected little-endian ELF32')
    header = struct.unpack_from('<16sHHIIIIIHHHHHH', data)
    offset, entsize, count, strings = header[6], header[11], header[12], header[13]
    raw = [struct.unpack_from('<IIIIIIIIII', data, offset + i * entsize) for i in range(count)]
    names = data[raw[strings][4]:raw[strings][4] + raw[strings][5]]
    def cstr(blob, start):
        return blob[start:blob.index(b'\0', start)].decode()
    level = next((int(m.group(1)) for p in case.parents if (m := re.fullmatch(r'Level(1|2|3|4|99)', p.name))), None)
    sections, instructions, symbols = [], [], {}
    for section in raw:
        name, typ, flags, address, start, size, link, _, _, entrysize = section
        name = cstr(names, name)
        sections.append(dict(name=name, address=address, size=size, flags=flags))
        if typ == 2:
            strings_section = raw[link]
            table = data[strings_section[4]:strings_section[4]+strings_section[5]]
            for pos in range(start, start + size, entrysize):
                n, value, _, _, _, index = struct.unpack_from('<IIIBBH', data, pos)
                if n and index:
                    symbols[cstr(table, n)] = value
        if flags & 4 and typ == 1:
            for pos in range(0, size, 4):
                word = struct.unpack_from('<I', data, start + pos)[0]
                mnemonic = instruction_name(word, level)
                item = dict(address=address+pos, word=word, instruction=mnemonic or 'unsupported', section=name)
                instructions.append(item)
                # Only our fixed boot scaffold may configure the cache mode;
                # this is provided setup, not a Level1-3 CP0 assignment.
                boot_config = (name in {'.start', '.startup'} and word >> 26 == 16
                               and ((word >> 11) & 31) == 16 and mnemonic in {'mfc0', 'mtc0'})
                prohibited = (mnemonic is None
                    or (level == 1 and mnemonic in {'beq','bne','blez','bgtz','bltz','bgez','jalr'}
                        and not (name == '.start' and word == 0x1000ffff))
                    or (level <= 2 and mnemonic in {'lb','lbu','lh','lhu','sb','sh'})
                    or (level <= 3 and mnemonic in {'mfc0','mtc0','eret'} and not boot_config)
                    or (level != 99 and word >> 26 == 16 and ((word >> 11) & 31) == 16 and not boot_config)) if level else False
                if prohibited:
                    raise ValueError(f'Level{level}: {mnemonic or "unsupported instruction"} 0x{word:08x} at 0x{address+pos:08x} in {name} exceeds level instruction scope')
    return dict(level=level, sections=sections, symbols=symbols, instructions=instructions)


if __name__ == '__main__':
    import sys
    print(helper_directory(Path(sys.argv[1]).resolve()))
