"""Synthetic GRP tests; no user group files are committed to the repository."""
import struct
import tempfile
import unittest
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from progman_groups import Group, Item, plan, word_sum


def make_group(count=16, depth=16):
    g = object.__new__(Group)
    g.header = b'PMCC' + b'\0' * 30
    header = bytearray(g.header)
    struct.pack_into('<H4h2h',header,8,2,0,0,500,300,21,200)
    header[28] = depth;header[29] = 1
    g.header=bytes(header)
    g.name=b'Example\0'
    g.global_tags=[struct.pack('<HHH',0x8000,0xFFFF,10)+b'PMCC']
    g.items=[]
    for i in range(count):
        tag=struct.pack('<HHH',0x8101,i,14)+b'C:\\APP\0\0'
        item=Item(i,(i*75,0,i,12,128,32*32*depth//8,0,0,0,0,0,0),
                  (('Program %d\0'%i).encode(),('APP%d.EXE\0'%i).encode(),b'APP.ICO\0'),
                  struct.pack('<5h2B',0,0,32,32,32*depth//8,1,depth),b'\xFF'*128,
                  bytes([i])* (32*32*depth//8),(tag,struct.pack('<HHHH',0x8102,i,8,0x1234),struct.pack('<HHH',0x8103,i,6)))
        g.items.append(item)
    return Group(g.build(g.items))


def identity(items):
    return [(x.fields[:6],x.strings,x.icon_header,x.and_plane,x.xor_plane,
             tuple(t[:2]+b'\0\0'+t[4:] for t in x.tags)) for x in items]


class Groups(unittest.TestCase):
    def test_roundtrip(self):
        g=make_group(12)
        self.assertEqual(identity(g.items),identity(Group(g.build(g.items)).items))
        self.assertEqual(g.split(32),[])

    def test_split_retains_items_icons_and_tags(self):
        g=make_group()
        parts=g.split(32)
        self.assertEqual(len(parts),2)
        rebuilt=[Group(data) for name,data in parts]
        self.assertEqual(identity(g.items),identity([i for h in rebuilt for i in h.items]))
        self.assertTrue(all(h.estimated_size(32)<60000 for h in rebuilt))
        self.assertTrue(all(word_sum(data)==0 for name,data in parts))
        for h in rebuilt:
            self.assertEqual([struct.unpack_from('<H',x.tags[0],2)[0] for x in h.items],list(range(len(h.items))))

    def test_invalid_inputs(self):
        data=make_group().data
        for broken in (data[:20], b'BAD!'+data[4:],data[:-1],data[:40]+bytes([data[40]^1])+data[41:]):
            with self.assertRaises((ValueError,struct.error)):Group(broken)

    def test_plan_and_idempotence(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);w=root/'WINDOWS';w.mkdir()
            g=make_group();(w/'AUDIO.GRP').write_bytes(g.data)
            (w/'PROGMAN.INI').write_text('[Settings]\nOrder=6\n[Groups]\nGroup6=C:\\WINDOWS\\AUDIO.GRP\n[Other]\nKey=Value\n')
            writes,report=plan(root)
            self.assertEqual(len(writes),3)
            self.assertEqual((w/'AUDIO.GRP').read_bytes(),g.data)
            for path,data in writes.items():path.write_bytes(data)
            ini=(w/'PROGMAN.INI').read_text()
            self.assertIn('Order=6 7',ini)
            self.assertLess(ini.index('Group7='),ini.index('[Other]'))
            self.assertEqual(plan(root),({},[]))


class Installer(unittest.TestCase):
    def test_split_group_rollback(self):
        import importlib.util
        installer=Path(__file__).resolve().parents[1]/'install.py'
        if not installer.exists():installer=Path(__file__).resolve().parents[2]/'outputs/kotl-s3-extreme/install.py'
        spec=importlib.util.spec_from_file_location('kotl_install',installer)
        module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
        with tempfile.TemporaryDirectory() as td:
            base=Path(td);root=base/'dos';win=root/'WINDOWS';system=win/'SYSTEM';system.mkdir(parents=True)
            package=base/'package';(package/'driver').mkdir(parents=True)
            module.HERE=package
            for name in module.FILES:(package/'driver'/name).write_bytes(('test '+name).encode())
            (win/'SYSTEM.INI').write_bytes(b'[boot]\r\ndisplay.drv=old.drv\r\n[386Enh]\r\ndisplay=old.386\r\n')
            (system/'WINVBE.386').write_bytes(b'old helper')
            group=make_group();(win/'AUDIO.GRP').write_bytes(group.data)
            (win/'PROGMAN.INI').write_text('[Settings]\nOrder=6\n[Groups]\nGroup6=C:\\WINDOWS\\AUDIO.GRP\n')
            before={p.relative_to(root):p.read_bytes() for p in root.rglob('*') if p.is_file()}
            backup=module.install(root)
            self.assertTrue((win/'KSG0001.GRP').is_file())
            self.assertTrue((win/'KSG0002.GRP').is_file())
            self.assertEqual((win/'AUDIO.GRP').read_bytes(),group.data)
            module.restore(backup)
            after={p.relative_to(root):p.read_bytes() for p in root.rglob('*') if p.is_file() and 'KOTLBAK' not in p.parts}
            self.assertEqual(before,after)


if __name__=='__main__':unittest.main()
