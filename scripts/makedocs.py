#!/usr/bin/env python3
"""Generate the Markdown ForceCommand API reference from header doc comments.

Sources:
  * fc_api.lst        - authoritative API function order/indices
  * src/*.h, src/libti99/*.h - public DECLARE_BANKED declarations + docs
  * fc_api_template   - public structs/constants/macros + docs
  * fcsdk/kscan.h      - keyboard constants + docs
  * fcsdk/ioports.h    - VDP port constants/helpers + docs
  * fcsdk/vocab.h      - speech vocabulary constants

Outputs (under docs/):
  * API.md
  * api/<domain>.md
  * api/types.md
  * api/constants.md
  * api/vocab.md
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys
from dataclasses import dataclass, field

ROOT = pathlib.Path(__file__).resolve().parent.parent
INCLUDE_GUARDS = {
    '_FC_API_H', '_KSCAN_H', '_IOPORTS_H', '_VOCAB_H',
    'FORCECOMMAND_GRAPHICS_H', '_TUI_H', '_SAMS_H',
}

DOMAIN_ORDER = [
    ('terminal', 'Terminal', 'term_', 'Text screen output, keyboard scanning, cursor control, and line input.'),
    ('var', 'Variables', 'var_', 'Read and write ForceCommand environment variables.'),
    ('exec', 'Execution', 'exec_, fc_', 'Run shell commands and exit an executable.'),
    ('str', 'Strings and Conversion', 'str_, hex_', 'String operations, integer parsing/formatting, and float conversion.'),
    ('dsr', 'Filesystem and DSR', 'dsr_, path_', 'DSR file I/O, catalogs, device lookup, and path parsing.'),
    ('lvl2', 'Level-2 I/O', 'lvl2_', 'Direct sector, file-block, and directory operations.'),
    ('sams', 'SAMS Memory', 'sams_', 'SAMS page mapping and allocator operations.'),
    ('gfx', 'Graphics', 'gfx_', 'High-level graphics modes, drawing primitives, sprites, tiles, and palettes.'),
    ('tui', 'Text UI (TUI)', 'tui_', 'Windows, widgets, events, dialogs, and menus over the text screen.'),
    ('snd', 'Sound', 'snd_', 'Programmatic sound-list playback.'),
    ('mouse', 'Mouse', 'mouse_', 'TIPI mouse input and F18A pointer control.'),
    ('speech', 'Speech', 'speech_', 'TMS5220 speech synthesizer control.'),
    ('tipi', 'TIPI', 'tipi_', 'TIPI raw messages, enable/disable, and user logging.'),
    ('net', 'Networking', 'tcp_, tls_', 'TIPI TCP and TLS socket operations.'),
    ('sockbuf', 'Socket Buffering', 'sockbuf_', 'Buffered line and stream reads over sockets.'),
    ('time', 'Time', 'time_', 'Read the current date and time.'),
    ('list', 'Lists', 'list_', 'Fixed-buffer LIFO stack of variable-length entries.'),
    ('audio', 'Audio', 'audio_', 'System beep and honk tones.'),
    ('vdp', 'Video / VDP', 'vdp_', 'Direct VDP cursor and character access.'),
    ('f18a-gpu', 'F18A GPU', 'f18a_gpu_', 'F18A/PICO9918 GPU block copy, fill, and compiled routine dispatch.'),
    ('sys', 'System Information', 'sys_', 'DSR/display/SAMS system information queries.'),
]

DOMAIN_RULES = {
    'terminal': lambda n: n.startswith('term_'),
    'var': lambda n: n.startswith('var_'),
    'exec': lambda n: n in ('exec_cmd', 'fc_exit'),
    'str': lambda n: n.startswith(('str_', 'hex_')),
    'dsr': lambda n: n.startswith(('dsr_', 'path_')),
    'lvl2': lambda n: n.startswith('lvl2_'),
    'sams': lambda n: n.startswith('sams_'),
    'gfx': lambda n: n.startswith('gfx_'),
    'tui': lambda n: n.startswith('tui_'),
    'snd': lambda n: n.startswith('snd_'),
    'mouse': lambda n: n.startswith('mouse_'),
    'speech': lambda n: n.startswith('speech_'),
    'tipi': lambda n: n.startswith('tipi_'),
    'net': lambda n: n.startswith(('tcp_', 'tls_')),
    'sockbuf': lambda n: n.startswith('sockbuf_'),
    'time': lambda n: n.startswith('time_'),
    'list': lambda n: n.startswith('list_'),
    'audio': lambda n: n.startswith('audio_'),
    'vdp': lambda n: n.startswith('vdp_'),
    'f18a-gpu': lambda n: n.startswith('f18a_gpu_'),
    'sys': lambda n: n.startswith('sys_'),
}
DOMAIN_BY_SLUG = {slug: (title, prefix, purpose) for slug, title, prefix, purpose in DOMAIN_ORDER}

CONSTANT_GROUPS = [
    ('api-macros', 'API entry macros and helpers', r'^(exit|FC_SYS|FC_API_INDEX|FC_SAMS_TRAMP_DATA|FC_SAMS_TRAMP|DECL_FC_API_CALL|FC_SAMS_BANKED|FC_SAMS_VOIDBANKED|FC_SAMS)$'),
    ('vdp-identification', 'VDP identification constants', r'^VDP_(F18A|PICO9918|9938|9958|9918|IS_F18A)$'),
    ('vdp-screen-modes', 'VDP screen mode constants', r'^VDP_SCREENMODE_'),
    ('colors', 'Color constants', r'^COLOR_'),
    ('graphics-modes', 'Graphics mode constants', r'^GFX_MODE_'),
    ('graphics-flags', 'Graphics screen and sprite flags', r'^GFX_(SCREEN|SPRITE)_'),
    ('graphics-results', 'Graphics result codes', r'^GFX_(OK|ERR_)'),
    ('graphics-capabilities', 'Graphics capability bits', r'^GFX_CAP_'),
    ('graphics-color-models', 'Graphics color models', r'^GFX_COLOR_'),
    ('graphics-operations', 'Graphics drawing operations and line styles', r'^GFX_(OP|LINE)_|^GFX_COLOR_DEFAULT$|^GFX_RGB$'),
    ('f18a-gpu', 'F18A GPU constants', r'^(F18A_GPU_|GPU_)'),
    ('dsr-types', 'DSR file type/mode bits', r'^DSR_TYPE_'),
    ('path-options', 'Path parsing option bits', r'^PR_'),
    ('mouse', 'Mouse button and pointer constants', r'^(MB_|MP_)'),
    ('transport', 'Socket transport constants', r'^(TCP|TLS)$'),
    ('variables', 'Variable status codes', r'^VAR_'),
    ('tui-flags', 'TUI border flags', r'^TUI_BF_'),
]


@dataclass
class FunctionDoc:
    name: str
    index: int
    ret: str
    args: str
    doc: str
    header: str
    domain: str = ''

    @property
    def signature(self) -> str:
        ret = ' '.join(self.ret.split())
        args = ' '.join(self.args.split())
        return f'{ret} {self.name}{args}'

    @property
    def macro(self) -> str:
        return 'FC_' + self.name.upper()


@dataclass
class Field:
    type: str
    name: str
    description: str = ''
    array: str = ''


@dataclass
class StructDoc:
    name: str
    doc: str
    fields: list[Field] = field(default_factory=list)
    header: str = ''


@dataclass
class EnumValue:
    name: str
    value: str
    description: str = ''


@dataclass
class EnumDoc:
    name: str
    doc: str
    values: list[EnumValue] = field(default_factory=list)
    header: str = ''


@dataclass
class TypedefDoc:
    name: str
    declaration: str
    doc: str
    header: str = ''


@dataclass
class ConstantDoc:
    name: str
    value: str
    doc: str
    header: str = ''
    params: str = ''


@dataclass
class HelperDoc:
    name: str
    signature: str
    doc: str
    header: str = ''


def read_lines(path: pathlib.Path) -> list[str]:
    return path.read_text(encoding='utf-8').splitlines()


def strip_comment_markers(lines: list[str]) -> str:
    body = []
    for line in lines:
        s = line.strip()
        if s in ('/**', '*/'):
            continue
        if s.startswith('/**'):
            s = s[3:]
        elif s.startswith('*'):
            s = s[1:]
        if s.endswith('*/'):
            s = s[:-2]
        if s.startswith(' '):
            s = s[1:]
        body.append(s.rstrip())
    while body and not body[0].strip():
        body.pop(0)
    while body and not body[-1].strip():
        body.pop()
    return '\n'.join(body)


def split_tags(doc: str, tag: str) -> tuple[str, dict[str, str]]:
    """Extract single-line @tag name description entries from a doc block."""
    entries: dict[str, str] = {}
    prose: list[str] = []
    for line in doc.splitlines():
        stripped = line.strip()
        prefix = '@' + tag + ' '
        if stripped.startswith(prefix):
            rest = stripped[len(prefix):]
            parts = rest.split(None, 1)
            if parts:
                entries[parts[0]] = parts[1].strip() if len(parts) > 1 else ''
            continue
        prose.append(line)
    return '\n'.join(prose).strip(), entries


def parse_headers() -> dict[str, FunctionDoc]:
    names = [line.strip() for line in read_lines(ROOT / 'fc_api.lst') if line.strip()]
    index = {name: i for i, name in enumerate(names)}
    occurrences: dict[str, list[tuple[str, str, str, str]]] = {n: [] for n in names}

    void_pat = re.compile(
        r'DECLARE_BANKED_VOID?\((\w+),\s*BANK\(\d+\),\s*\w+,\s*(\([^\)]*\)),\s*(\([^\)]*\))\)'
    )
    ret_pat = re.compile(
        r'DECLARE_BANKED?\((\w+),\s*BANK\(\d+\),\s*([^,]+),\s*\w+,\s*(\([^\)]*\)),\s*(\([^\)]*\))\)'
    )

    header_paths = sorted((ROOT / 'src').glob('*.h')) + sorted((ROOT / 'src' / 'libti99').glob('*.h'))
    for path in header_paths:
        lines = read_lines(path)
        pending_doc = None
        i = 0
        while i < len(lines):
            line = lines[i]
            stripped = line.strip()
            if stripped.startswith('/**'):
                block = [line]
                if not stripped.endswith('*/') or stripped == '/**':
                    i += 1
                    while i < len(lines):
                        block.append(lines[i])
                        if '*/' in lines[i]:
                            break
                        i += 1
                pending_doc = strip_comment_markers(block)
                i += 1
                continue
            if stripped.startswith(('/*', '*', '//')) or not stripped:
                i += 1
                continue
            if 'DECLARE_BANKED' in line:
                m = void_pat.search(line)
                if m:
                    ret, args = 'void', m.group(2)
                    name = m.group(1)
                else:
                    m = ret_pat.search(line)
                    if not m:
                        pending_doc = None
                        i += 1
                        continue
                    name, ret, args = m.group(1), m.group(2), m.group(3)
                if name in occurrences:
                    occurrences[name].append((ret, args, pending_doc or '', str(path.relative_to(ROOT))))
                pending_doc = None
            else:
                pending_doc = None
            i += 1

    functions: dict[str, FunctionDoc] = {}
    errors = []
    for name in names:
        occ = occurrences[name]
        if not occ:
            errors.append(f'no DECLARE_BANKED entry found for API function {name}')
            continue
        documented = [o for o in occ if o[2].strip()]
        if not documented:
            errors.append(f'missing doc comment for API function {name}')
            continue
        ret, args, doc, header = documented[-1]
        # Keep duplicate declarations consistent.
        for oret, oargs, _, oheader in occ:
            if ' '.join(oret.split()) != ' '.join(ret.split()) or ' '.join(oargs.split()) != ' '.join(args.split()):
                errors.append(f'conflicting declarations for {name} in {oheader} and {header}')
        functions[name] = FunctionDoc(name, index[name], ret, args, doc, header)

    if errors:
        raise SystemExit('error: ' + '\n'.join(errors))
    return functions


def parse_template_symbols() -> tuple[list[StructDoc], list[EnumDoc], list[TypedefDoc], list[ConstantDoc]]:
    structs: list[StructDoc] = []
    enums: list[EnumDoc] = []
    typedefs: list[TypedefDoc] = []
    constants: list[ConstantDoc] = []
    path = ROOT / 'fc_api_template'
    header = path.name
    lines = read_lines(path)

    i = 0
    pending: str | None = None
    while i < len(lines):
        line = lines[i]
        stripped = line.strip()
        if stripped.startswith('/**'):
            block = [line]
            if not stripped.endswith('*/') or stripped == '/**':
                i += 1
                while i < len(lines):
                    block.append(lines[i])
                    if '*/' in lines[i]:
                        break
                    i += 1
            pending = strip_comment_markers(block)
            i += 1
            continue
        if stripped.startswith(('/*', '*', '//')) or not stripped:
            i += 1
            continue

        if stripped.startswith('struct ') and '{' in stripped:
            m = re.match(r'struct\s+(\w+)\s*\{', stripped)
            if m:
                name = m.group(1)
                doc = pending or ''
                pending = None
                prose, field_docs = split_tags(doc, 'field')
                body_lines = []
                i += 1
                while i < len(lines) and not lines[i].strip().startswith('};'):
                    body_lines.append(lines[i])
                    i += 1
                fields = []
                for fline in body_lines:
                    fs = fline.strip()
                    if not fs or fs.startswith(('/*', '*', '//', '#')):
                        continue
                    inline_comment = ''
                    if '//' in fs:
                        fs, inline_comment = fs.split('//', 1)
                        inline_comment = inline_comment.strip()
                    fs = re.sub(r'/\*.*?\*/', '', fs).strip()
                    fm = re.match(r'^(.+?)\s+(\w+)(\[[^\]]*\])?\s*;', fs)
                    if not fm:
                        continue
                    ftype = fm.group(1).strip()
                    fname = fm.group(2)
                    farray = (fm.group(3) or '').strip()
                    fields.append(Field(ftype, fname, field_docs.get(fname, inline_comment), farray))
                structs.append(StructDoc(name, prose, fields, header))
                i += 1
                continue

        if stripped.startswith('enum ') and '{' in stripped:
            m = re.match(r'enum\s+(\w+)\s*\{', stripped)
            if m:
                name = m.group(1)
                doc = pending or ''
                pending = None
                prose, val_docs = split_tags(doc, 'value')
                body = stripped.split('{', 1)[1]
                body_lines = []
                i += 1
                while True:
                    if '}' in body:
                        body = body.split('}', 1)[0]
                        body_lines.append(body)
                        break
                    body_lines.append(body)
                    if i >= len(lines):
                        break
                    body = lines[i].strip()
                    if body.startswith('}'):
                        break
                    i += 1
                values: list[EnumValue] = []
                next_val = 0
                for raw in body_lines:
                    for item in raw.split(','):
                        item = item.strip()
                        if not item:
                            continue
                        if '//' in item:
                            item, _ = item.split('//', 1)
                            item = item.strip()
                        vm = re.match(r'^(\w+)(?:\s*=\s*(.+))?$', item)
                        if not vm:
                            continue
                        vname = vm.group(1)
                        if vm.group(2):
                            expr = vm.group(2).strip()
                            try:
                                next_val = int(expr, 0) + 1
                            except ValueError:
                                next_val += 1
                            value = expr
                        else:
                            value = str(next_val)
                            next_val += 1
                        values.append(EnumValue(vname, value, val_docs.get(vname, '')))
                enums.append(EnumDoc(name, prose, values, header))
                i += 1
                continue

        if stripped.startswith('typedef ') and stripped.endswith(';'):
            doc = pending or ''
            pending = None
            fm = re.match(r'^typedef\s+.*\(\s*\*\s*(\w+)\s*\)\s*\(.*\)\s*;$', stripped)
            if fm:
                tname = fm.group(1)
            else:
                tname = stripped.rstrip(';').split()[-1]
            typedefs.append(TypedefDoc(tname, stripped[:-1].strip(), doc, header))
            i += 1
            continue

        if stripped.startswith('#define '):
            m = re.match(r'#define\s+(\w+)(\([^)]*\))?\s*(.*)$', stripped)
            if m:
                name = m.group(1)
                params = m.group(2) or ''
                if name not in INCLUDE_GUARDS:
                    value = m.group(3).strip()
                    # Join backslash-continued macro definitions.
                    while value.endswith('\\') and i + 1 < len(lines):
                        value = value[:-1].rstrip()
                        i += 1
                        value += ' ' + lines[i].strip()
                    value = re.sub(r'/\*.*?\*/', '', value)
                    value = re.sub(r'\s*//.*$', '', value).strip()
                    constants.append(ConstantDoc(name, value, pending or '', header, params))
                pending = None
            i += 1
            continue

        pending = None
        i += 1

    return structs, enums, typedefs, constants


def parse_sdk_header(path: pathlib.Path) -> tuple[list[ConstantDoc], list[HelperDoc], list[StructDoc], list[EnumDoc], list[TypedefDoc]]:
    constants: list[ConstantDoc] = []
    helpers: list[HelperDoc] = []
    structs: list[StructDoc] = []
    enums: list[EnumDoc] = []
    typedefs: list[TypedefDoc] = []
    header = str(path.relative_to(ROOT))
    lines = read_lines(path)

    i = 0
    pending: str | None = None
    while i < len(lines):
        line = lines[i]
        stripped = line.strip()
        if stripped.startswith('/**'):
            block = [line]
            if not stripped.endswith('*/') or stripped == '/**':
                i += 1
                while i < len(lines):
                    block.append(lines[i])
                    if '*/' in lines[i]:
                        break
                    i += 1
            pending = strip_comment_markers(block)
            i += 1
            continue
        if stripped.startswith(('/*', '*', '//')) or not stripped:
            i += 1
            continue
        if stripped.startswith('#define '):
            m = re.match(r'#define\s+(\w+)(\([^)]*\))?\s*(.*)$', stripped)
            if m:
                name = m.group(1)
                if name not in INCLUDE_GUARDS:
                    value = m.group(3).strip()
                    value = re.sub(r'/\*.*?\*/', '', value)
                    value = re.sub(r'\s*//.*$', '', value).strip()
                    constants.append(ConstantDoc(name, value, pending or '', header, m.group(2) or ''))
                pending = None
            i += 1
            continue
        if re.match(r'^inline\s+', stripped) and '(' in stripped:
            # Collect to the opening brace (inline definitions in ioports.h are single-line except the signature/body).
            sig = stripped
            if '{' in sig:
                sig = sig.split('{', 1)[0].strip()
            sig = re.sub(r'^inline\s+', '', sig).strip()
            sig = ' '.join(sig.split())
            m = re.search(r'(\w+)\s*\(', sig)
            if m:
                helpers.append(HelperDoc(m.group(1), sig, pending or '', header))
            pending = None
            i += 1
            continue
        pending = None
        i += 1
    return constants, helpers, structs, enums, typedefs


def parse_vocab() -> list[ConstantDoc]:
    out = []
    path = ROOT / 'fcsdk' / 'vocab.h'
    for line in read_lines(path):
        m = re.match(r'^#define\s+(VOCAB_\w+)\s+(\S+)', line.strip())
        if m:
            out.append(ConstantDoc(m.group(1), m.group(2), '', str(path.relative_to(ROOT))))
    return out


def assign_domains(functions: dict[str, FunctionDoc]) -> None:
    for name, fn in functions.items():
        for slug, _title, _prefix, _purpose in DOMAIN_ORDER:
            if DOMAIN_RULES[slug](name):
                fn.domain = slug
                break
        else:
            raise SystemExit(f'error: no API domain rule for {name}')


def escape_cell(text: str) -> str:
    text = ' '.join(text.split())
    return text.replace('|', '\\|').replace('\n', ' ')


def first_paragraph(doc: str) -> str:
    doc = doc.strip()
    if not doc:
        return ''
    parts = re.split(r'\n\s*\n', doc, maxsplit=1)
    return ' '.join(parts[0].split())


def code_escape(text: str) -> str:
    return text.replace('`', '\\`')


def md_table(headers: list[str], rows: list[list[str]]) -> list[str]:
    out = [
        '| ' + ' | '.join(headers) + ' |',
        '| ' + ' | '.join(['---'] * len(headers)) + ' |',
    ]
    for row in rows:
        out.append('| ' + ' | '.join(row) + ' |')
    return out


def render_function_domain(slug: str, functions: list[FunctionDoc]) -> str:
    title, _prefix, purpose = DOMAIN_BY_SLUG[slug]
    lines = [
        '<!-- Generated by scripts/makedocs.py. Do not edit by hand. -->',
        '',
        f'# {title} API',
        '',
    ]
    intro_path = ROOT / 'scripts' / 'api_intro' / f'{slug}.md'
    if intro_path.exists():
        intro = intro_path.read_text(encoding='utf-8').strip()
        if intro:
            lines.extend([intro, ''])
    else:
        lines.extend([purpose, ''])
    lines.extend([
        '## Summary',
        '',
    ])
    rows = []
    for fn in functions:
        summary = escape_cell(first_paragraph(fn.doc))
        rows.append([
            f'[`{fn.name}`](#{fn.name})',
            f'`0x{fn.index:02X}`',
            f'`{escape_cell(fn.signature)}`',
            summary,
        ])
    lines.extend(md_table(['Function', 'API', 'Signature', 'Description'], rows))
    for fn in functions:
        lines.extend([
            '',
            f'## {fn.name}',
            '',
            f'**API index:** `0x{fn.index:02X}` (`{fn.macro}`)',
            '',
            '```c',
            fn.signature,
            '```',
            '',
            fn.doc.strip(),
        ])
    return '\n'.join(lines) + '\n'


def render_types(structs: list[StructDoc], enums: list[EnumDoc], typedefs: list[TypedefDoc]) -> str:
    lines = [
        '<!-- Generated by scripts/makedocs.py. Do not edit by hand. -->',
        '',
        '# SDK Data Types and Structures',
        '',
        'Public structures, enums, and typedefs declared by `fc_api.h`.',
        '',
        '## Structures',
    ]
    for st in structs:
        lines.extend(['', f'### struct {st.name}', '', st.doc.strip(), '', '```c', f'struct {st.name} {{'])
        for f in st.fields:
            lines.append(f'    {f.type} {f.name}{f.array};')
        lines.extend(['};', '```', ''])
        rows = []
        for f in st.fields:
            rows.append([f'`{f.name}`', f'`{escape_cell(f.type + f.array)}`', escape_cell(f.description)])
        lines.extend(md_table(['Field', 'Type', 'Description'], rows))
    lines.extend(['', '## Enums'])
    for en in enums:
        lines.extend(['', f'### enum {en.name}', '', en.doc.strip(), '', '```c', f'enum {en.name} {{'])
        for v in en.values:
            lines.append(f'    {v.name} = {v.value},')
        lines.extend(['};', '```', ''])
        rows = [[f'`{v.name}`', f'`{v.value}`', escape_cell(v.description)] for v in en.values]
        lines.extend(md_table(['Value', 'Number', 'Description'], rows))
    lines.extend(['', '## Typedefs'])
    for td in typedefs:
        lines.extend(['', f'### {td.name}', '', td.doc.strip(), '', '```c', td.declaration + ';', '```'])
    return '\n'.join(lines) + '\n'


def render_constants(constants: list[ConstantDoc], helpers: list[HelperDoc], functions: dict[str, FunctionDoc]) -> str:
    lines = [
        '<!-- Generated by scripts/makedocs.py. Do not edit by hand. -->',
        '',
        '# SDK Constants and Macros',
        '',
        'Constants, macros, and inline helpers declared by the ForceCommand SDK headers.',
        '',
        '## `fc_api.h`',
    ]
    api_constants = [c for c in constants if c.header == 'fc_api_template']
    remaining = list(api_constants)
    for gid, title, pattern in CONSTANT_GROUPS:
        regex = re.compile(pattern)
        group = [c for c in api_constants if regex.match(c.name)]
        if not group:
            continue
        remaining = [c for c in remaining if c not in group]
        lines.extend(['', f'### {title}', ''])
        rows = []
        for c in group:
            name = c.name + c.params
            value = c.value if c.value else ''
            if len(value) > 80:
                value = value[:77] + '...'
            rows.append([f'`{name}`', f'`{escape_cell(value)}`', escape_cell(c.doc)])
        lines.extend(md_table(['Constant', 'Value', 'Description'], rows))
    if remaining:
        lines.extend(['', '### Other constants', ''])
        rows = [[f'`{c.name + c.params}`', f'`{escape_cell(c.value)}`', escape_cell(c.doc)] for c in api_constants if c in remaining]
        lines.extend(md_table(['Constant', 'Value', 'Description'], rows))

    lines.extend([
        '',
        '### API index constants',
        '',
        'Each API function has a generated `FC_*` index constant defined by `fc_api.h`.',
        '',
    ])
    rows = [[f'`{fn.macro}`', f'`0x{fn.index:02X}`', f'`{fn.name}`'] for fn in sorted(functions.values(), key=lambda f: f.index)]
    lines.extend(md_table(['Constant', 'Value', 'Function'], rows))

    # Other SDK headers (kscan, ioports)
    for header_rel, title in [('fcsdk/kscan.h', '`kscan.h`'), ('fcsdk/ioports.h', '`ioports.h`')]:
        hconsts = [c for c in constants if c.header == header_rel]
        hhelpers = [h for h in helpers if h.header == header_rel]
        if not hconsts and not hhelpers:
            continue
        lines.extend(['', f'## {title}'])
        if hconsts:
            lines.extend(['', '### Constants', ''])
            rows = [[f'`{c.name}`', f'`{escape_cell(c.value)}`', escape_cell(c.doc)] for c in hconsts]
            lines.extend(md_table(['Constant', 'Value', 'Description'], rows))
        if hhelpers:
            lines.extend(['', '### Inline helpers', ''])
            for h in hhelpers:
                lines.extend([f'**`{h.signature}`**', '', h.doc.strip(), ''])
    return '\n'.join(lines) + '\n'


def render_vocab(vocab: list[ConstantDoc]) -> str:
    lines = [
        '<!-- Generated by scripts/makedocs.py. Do not edit by hand. -->',
        '',
        '# Speech Vocabulary Constants',
        '',
        'PHROM phrase addresses defined in `vocab.h` for use with `speech_say_vocab()`.',
        '',
    ]
    rows = [[f'`{c.name}`', f'`{c.value}`'] for c in vocab]
    lines.extend(md_table(['Constant', 'PHROM Address'], rows))
    return '\n'.join(lines) + '\n'


def render_api_index(functions: dict[str, FunctionDoc]) -> str:
    lines = [
        '<!-- Generated by scripts/makedocs.py. Do not edit by hand. -->',
        '',
        '# ForceCommand API Reference',
        '',
        'This is the ForceCommand 3.0 API reference, generated from the C SDK headers',
        'and the API table. The header `fcsdk/fc_api.h` is generated by',
        '`scripts/makeapi.py`; do not edit this page or the generated `api/` pages by',
        'hand.',
        '',
        f'There are **{len(functions)} API functions**. See the',
        '[API Guide](APIGuide.md) for calling conventions and migration notes.',
        'The old 2.x reference is preserved as [API 2.x](API-2.x.md).',
        '',
        '## API Domains',
        '',
    ]
    rows = []
    for slug, title, prefix, purpose in DOMAIN_ORDER:
        fns = [fn for fn in functions.values() if fn.domain == slug]
        if not fns:
            continue
        rows.append([
            f'[{title}](api/{slug}.md)',
            f'`{prefix}`',
            str(len(fns)),
            escape_cell(purpose),
        ])
    lines.extend(md_table(['Domain', 'Prefix', 'Functions', 'Purpose'], rows))
    lines.extend([
        '',
        '## SDK Reference',
        '',
        '* [SDK Data Types and Structures](api/types.md)',
        '* [SDK Constants and Macros](api/constants.md)',
        '* [Speech Vocabulary Constants](api/vocab.md)',
        '',
        '```{toctree}',
        ':maxdepth: 2',
        ':hidden:',
        '',
    ])
    for slug, _title, _prefix, _purpose in DOMAIN_ORDER:
        if any(fn.domain == slug for fn in functions.values()):
            lines.append(f'api/{slug}')
    lines.extend(['api/types', 'api/constants', 'api/vocab', '```'])
    return '\n'.join(lines) + '\n'


def build_docs() -> dict[pathlib.Path, str]:
    functions = parse_headers()
    assign_domains(functions)
    structs, enums, typedefs, constants = parse_template_symbols()
    helpers: list[HelperDoc] = []
    for rel in ['fcsdk/kscan.h', 'fcsdk/ioports.h']:
        hc, hh, hs, he, ht = parse_sdk_header(ROOT / rel)
        constants.extend(hc)
        helpers.extend(hh)
    vocab = parse_vocab()

    errors: list[str] = []
    for st in structs:
        if not st.doc.strip():
            errors.append(f'missing doc comment for struct {st.name}')
        for f in st.fields:
            if not f.description.strip():
                errors.append(f'missing description for field {st.name}.{f.name}')
    for en in enums:
        if not en.doc.strip():
            errors.append(f'missing doc comment for enum {en.name}')
        for v in en.values:
            if not v.description.strip():
                errors.append(f'missing description for enum value {en.name}.{v.name}')
    for td in typedefs:
        if not td.doc.strip():
            errors.append(f'missing doc comment for typedef {td.name}')
    for c in constants:
        if not c.doc.strip():
            errors.append(f'missing doc comment for constant {c.name}')
    if errors:
        raise SystemExit('error: ' + '\n'.join(errors))

    outputs: dict[pathlib.Path, str] = {}
    outputs[ROOT / 'docs' / 'API.md'] = render_api_index(functions)
    for slug, _title, _prefix, _purpose in DOMAIN_ORDER:
        fns = [fn for fn in functions.values() if fn.domain == slug]
        if fns:
            outputs[ROOT / 'docs' / 'api' / f'{slug}.md'] = render_function_domain(slug, fns)
    outputs[ROOT / 'docs' / 'api' / 'types.md'] = render_types(structs, enums, typedefs)
    outputs[ROOT / 'docs' / 'api' / 'constants.md'] = render_constants(constants, helpers, functions)
    outputs[ROOT / 'docs' / 'api' / 'vocab.md'] = render_vocab(vocab)
    return outputs


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--check', action='store_true', help='verify generated docs are up to date without writing')
    args = ap.parse_args()
    outputs = build_docs()
    stale = []
    for path, content in outputs.items():
        if args.check:
            existing = path.read_text(encoding='utf-8') if path.exists() else None
            if existing != content:
                stale.append(str(path.relative_to(ROOT)))
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            if not path.exists() or path.read_text(encoding='utf-8') != content:
                path.write_text(content, encoding='utf-8')
                print(f'wrote {path.relative_to(ROOT)}')
    if args.check:
        if stale:
            print('stale generated docs:', ', '.join(stale), file=sys.stderr)
            return 1
        print('API documentation is up to date')
    return 0


if __name__ == '__main__':
    sys.exit(main())
