"""Keep Windows 3.1 Program Manager groups below their 64 KiB limit.

Only oversized active groups are split. Original files are left untouched;
callers must back up PROGMAN.INI and record newly created files for rollback.
The file layout follows the Windows 3.1 SDK with KB86334 corrections.
SPDX-License-Identifier: GPL-3.0-or-later
"""
from dataclasses import dataclass
from pathlib import Path
import math
import re
import struct

LIMIT = 60000  # leave headroom for icon conversion and group names


def word_sum(data):
    padded = data + b'\0' * (len(data) & 1)
    return sum(struct.unpack('<%dH' % (len(padded) // 2), padded)) & 0xFFFF


@dataclass(frozen=True)
class Item:
    slot: int
    fields: tuple
    strings: tuple
    icon_header: bytes
    and_plane: bytes
    xor_plane: bytes
    tags: tuple

    def estimate(self, depth):
        if len(self.icon_header) < 12:
            raise ValueError('icon header is too short')
        width, height = struct.unpack_from('<hh', self.icon_header, 4)
        if width <= 0 or height <= 0:
            raise ValueError('invalid icon dimensions')
        row = ((width * depth + 15) // 16) * 2
        mask = ((width + 15) // 16) * 2 * height
        return 2 + 24 + sum(len(s) for s in self.strings) + len(self.icon_header) + mask + row * height + sum(len(t) for t in self.tags)


class Group:
    def __init__(self, data):
        self.data = data
        if len(data) < 34 or data[:4] != b'PMCC' or word_sum(data):
            raise ValueError('invalid group signature, size or checksum')
        self.end = struct.unpack_from('<H', data, 6)[0]
        count = struct.unpack_from('<H', data, 32)[0]
        if not 34 + count * 2 <= self.end <= len(data):
            raise ValueError('invalid group item table')
        self.header = data[:34]
        self.name = self.string(struct.unpack_from('<H', data, 22)[0])
        self.global_tags = []
        tags = {}
        pos = self.end
        while pos < len(data):
            if pos + 6 > len(data):
                raise ValueError('truncated group tag')
            kind, slot, size = struct.unpack_from('<HHH', data, pos)
            if kind == 0xFFFF:
                if pos + 6 != len(data):
                    raise ValueError('unexpected bytes after group tags')
                break
            if size < 6 or pos + size > len(data):
                raise ValueError('invalid group tag size')
            value = data[pos:pos + size]
            if slot == 0xFFFF:
                self.global_tags.append(value)
            elif slot < count:
                tags.setdefault(slot, []).append(value)
            else:
                raise ValueError('group tag references an invalid item')
            pos += size
        self.items = []
        for slot in range(count):
            offset = struct.unpack_from('<H', data, 34 + slot * 2)[0]
            if not offset:
                continue
            fields = struct.unpack('<12H', self.block(offset, 24))
            icon = [self.block(fields[6 + i], fields[3 + i]) for i in range(3)]
            strings = tuple(self.string(p) for p in fields[9:12])
            self.items.append(Item(slot, fields, strings, *icon, tuple(tags.get(slot, ()))))

    def block(self, offset, size):
        if offset < 34 or offset + size > self.end:
            raise ValueError('group data points outside its resource area')
        return self.data[offset:offset + size]

    def string(self, offset):
        if not 34 <= offset < self.end:
            raise ValueError('invalid group string offset')
        end = self.data.find(b'\0', offset, self.end)
        if end < 0:
            raise ValueError('unterminated group string')
        return self.data[offset:end + 1]

    def estimated_size(self, depth):
        return 34 + len(self.name) + sum(len(t) for t in self.global_tags) + 6 + sum(i.estimate(depth) for i in self.items)

    def split(self, depth=32, limit=LIMIT):
        if self.estimated_size(depth) <= limit:
            return []
        # Balanced contiguous parts retain the original shortcut order.
        for count in range(2, len(self.items) + 1):
            chunk = math.ceil(len(self.items) / count)
            parts = [self.items[n:n + chunk] for n in range(0, len(self.items), chunk)]
            names = [self.name[:-1] + (' (%d)' % (n + 1)).encode('ascii') + b'\0' for n in range(len(parts))]
            if all(34 + len(name) + 6 + sum(len(t) for t in self.global_tags) + sum(i.estimate(depth) for i in items) <= limit
                   for name, items in zip(names, parts)):
                return [(name, self.build(items, name)) for name, items in zip(names, parts)]
        raise ValueError('an individual icon exceeds the group size limit')

    def build(self, items, name=None):
        name = self.name if name is None else name
        out = bytearray(self.header + b'\0' * (len(items) * 2))
        def append(value):
            offset = len(out)
            out.extend(value)
            if len(out) > 65535:
                raise ValueError('rebuilt group exceeds 64 KiB')
            return offset
        struct.pack_into('<H', out, 22, append(name))
        struct.pack_into('<H', out, 32, len(items))
        tags = list(self.global_tags)
        for index, item in enumerate(items):
            fields = list(item.fields)
            offset = append(b'\0' * 24)
            struct.pack_into('<H', out, 34 + index * 2, offset)
            for i, blob in enumerate((item.icon_header, item.and_plane, item.xor_plane)):
                fields[3 + i] = len(blob)
                fields[6 + i] = append(blob)
            for i, text in enumerate(item.strings):
                fields[9 + i] = append(text)
            struct.pack_into('<12H', out, offset, *fields)
            for tag in item.tags:
                tag = bytearray(tag)
                struct.pack_into('<H', tag, 2, index)
                tags.append(bytes(tag))
        struct.pack_into('<H', out, 6, len(out))
        if tags:
            out.extend(b''.join(tags))
            out.extend(struct.pack('<HHH', 0xFFFF, 0xFFFF, 0))
        if len(out) > 65535:
            raise ValueError('rebuilt group and tags exceed 64 KiB')
        struct.pack_into('<H', out, 4, 0)
        struct.pack_into('<H', out, 4, (-word_sum(bytes(out))) & 0xFFFF)
        return bytes(out)


def child(parent, name):
    return next((p for p in parent.iterdir() if p.name.casefold() == name.casefold()), parent / name)


def plan(root, depth=32):
    """Return {path: bytes} plus report lines without changing any files."""
    root = root.resolve()
    win = child(root, 'WINDOWS')
    ini = child(win, 'PROGMAN.INI')
    if not ini.is_file():
        return {}, []
    lines = ini.read_bytes().decode('cp1252').splitlines()
    section = ''
    refs = []
    ids = set()
    for index, line in enumerate(lines):
        if line.strip().startswith('['):
            section = line.strip().casefold()
        elif section == '[groups]':
            match = re.match(r'\s*Group(\d+)\s*=\s*(.*?)\s*$', line, re.I)
            if match:
                number = int(match[1]); ids.add(number)
                refs.append((index, number, match[2].strip('"')))
    writes, report, additions = {}, [], []
    added_after = {}
    next_id = max(ids, default=0) + 1
    next_file = 1
    for index, number, guest in refs:
        if not re.match(r'^C:\\', guest, re.I):
            continue
        path = root
        for component in guest[3:].replace('/', '\\').split('\\'):
            if not component or component in ('.', '..'):
                raise ValueError('invalid group file path')
            path = child(path, component)
        if not path.resolve().is_relative_to(root) or not path.is_file():
            raise ValueError('group file is missing or outside DOS root: ' + guest)
        group = Group(path.read_bytes())
        parts = group.split(depth)
        if not parts:
            continue
        generated = []
        for part_index, (name, data) in enumerate(parts):
            if part_index:
                # Give each additional minimized group its own initial row.
                data = bytearray(data)
                x, y = struct.unpack_from('<hh', data, 18)
                y = min(32000, y + part_index * 75)
                struct.pack_into('<hh', data, 18, x, y)
                struct.pack_into('<H', data, 4, 0)
                struct.pack_into('<H', data, 4, (-word_sum(bytes(data))) & 0xFFFF)
                data = bytes(data)
            while True:
                filename = 'KSG%04d.GRP' % next_file
                next_file += 1
                dest = child(win, filename)
                if not dest.exists() and dest not in writes:
                    break
            writes[dest] = data
            generated.append('C:\\' + win.name + '\\' + dest.name)
        lines[index] = 'Group%d=%s' % (number, generated[0])
        for guest_new in generated[1:]:
            additions.append('Group%d=%s' % (next_id, guest_new))
            added_after.setdefault(number, []).append(next_id)
            next_id += 1
        report.append('%s: %d shortcuts, estimated %d bytes at %d bpp; split into %d groups' %
                      (path.name, len(group.items), group.estimated_size(depth), depth, len(parts)))
    if writes:
        section = ''
        for index, line in enumerate(lines):
            if line.strip().startswith('['):
                section = line.strip().casefold()
            elif section == '[settings]' and re.match(r'\s*Order\s*=', line, re.I):
                order = []
                for token in line.split('=', 1)[1].split():
                    value = int(token)
                    order.append(value)
                    order.extend(added_after.get(value, []))
                for values in added_after.values():
                    order.extend(v for v in values if v not in order)
                lines[index] = 'Order=' + ' '.join(map(str, order))
        # Add new group references inside [Groups], not at the end of another section.
        pos = next(i + 1 for i, line in enumerate(lines) if line.strip().casefold() == '[groups]')
        while pos < len(lines) and not lines[pos].strip().startswith('['):
            pos += 1
        lines[pos:pos] = additions
        writes[ini] = ('\r\n'.join(lines) + '\r\n').encode('cp1252')
    return writes, report
