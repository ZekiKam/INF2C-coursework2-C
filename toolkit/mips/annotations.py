"""Translate standalone interrupt comments; leave strings and other comments alone."""
import re

TOKENS = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|/\*.*?\*/|//[^\n]*', re.DOTALL)
MARKER = re.compile(r'//\s*@interrupt\s+(external)\s+([A-Za-z_][A-Za-z_0-9]*)\s*')
END = re.compile(r'//\s*@interrupt\s+end\s*')


def translate(text, filename):
    """Return translated C, handler names and events.

    Each event is a dict: marker (begin event number), mask, until (end event
    number or None). `// @interrupt external X` opens a range and
    `// @interrupt end` closes the most recent one; a range without an end, or
    whose end immediately follows its begin, is a fixed point.
    """
    handlers = []
    events = []
    markers = [0]
    open_event = [None]
    def line_of(match):
        return text.count('\n', 0, match.start()) + 1
    def next_marker(match):
        markers[0] += 1
        if markers[0] > 1024:
            raise SystemExit(f'{filename}: at most 1024 interrupt markers are supported')
        return markers[0]
    def replace(match):
        token = match.group()
        if not re.match(r'//\s*@interrupt\b', token):
            return token
        prefix = text[text.rfind('\n', 0, match.start()) + 1:match.start()]
        if prefix.strip():
            raise SystemExit(f'{filename}:{line_of(match)}: interrupt annotations must be on their own line')
        if END.fullmatch(token):
            if open_event[0] is None:
                raise SystemExit(f'{filename}:{line_of(match)}: // @interrupt end without a matching begin')
            event = open_event[0]
            open_event[0] = None
            between = text[event['_end']:match.start()]
            if not TOKENS.sub('', between).strip():
                return ''  # Adjacent begin/end: a fixed point, no range.
            event['until'] = next_marker(match)
            return f'benchmark_event({event["until"]});'
        marker = MARKER.fullmatch(token)
        if not marker:
            raise SystemExit(f'{filename}:{line_of(match)}: use // @interrupt external entry_name or // @interrupt end')
        name = marker[2]
        if name not in handlers:
            handlers.append(name)
        if len(handlers) > 1:
            raise SystemExit(f'{filename}: this draft supports one external interrupt entry')
        event = {'marker': next_marker(match), 'mask': 1 << handlers.index(name),
                 'until': None, '_end': match.end()}
        events.append(event)
        open_event[0] = event
        return f'benchmark_event({event["marker"]});'
    translated = TOKENS.sub(replace, text)
    for event in events:
        del event['_end']
    if handlers:
        translated = 'extern void benchmark_event(unsigned int marker);\n' + translated
    return translated, handlers, events


def parse_entries(text, filename):
    entries = {}
    current = None
    for match in TOKENS.finditer(text):
        token = match.group()
        if not re.match(r'//\s*@(entry|call|return)\b', token):
            continue
        line = text.count('\n', 0, match.start()) + 1
        prefix = text[text.rfind('\n', 0, match.start()) + 1:match.start()]
        directive = re.fullmatch(r'//\s*@(entry|call|return)\s+([A-Za-z_][A-Za-z_0-9]*)\s*', token)
        def fail():
            raise SystemExit(f'{filename}:{line}: expected @entry name, @call function, @return eret in that order')
        if prefix.strip() or not directive:
            fail()
        kind, value = directive.groups()
        if kind == 'entry':
            if current is not None or value in entries:
                fail()
            current = [value, None]
        elif kind == 'call':
            if current is None or current[1] is not None:
                fail()
            current[1] = value
        else:
            if current is None or current[1] is None or value != 'eret':
                fail()
            entries[current[0]] = current[1]
            current = None
    if current is not None:
        raise SystemExit(f'{filename}: incomplete interrupt entry; missing @call or @return eret')
    return entries
