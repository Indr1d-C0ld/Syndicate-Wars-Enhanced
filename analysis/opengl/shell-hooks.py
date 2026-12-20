"""Instrument only the GL copies of the native fragment producers."""
from pathlib import Path
src = Path('../../fx/src')
building = (src/'building.c').read_text()
a = building.index('    asm volatile (', building.index('ushort explode_thing_building('))
b = building.index('    return ret;', a)
building = building[:a] + '''    extern void shell_capture(int);
    shell_capture(0);
''' + building[a:b] + '''    shell_capture(thing);
''' + building[b:]
Path('melchior-building.c').write_text(building)
pieces = (src/'thing_expld.c').read_text()
key = '    p_neface = &ex_faces[eface];'
if pieces.count(key) != 2:
    raise SystemExit('Suddivisione dei frammenti non riconosciuta')
pieces = pieces.replace(key, key+'''
    { extern void shell_child(int,int);
      shell_child(eface, p_exface-ex_faces); }''')
Path('melchior-thing_expld.c').write_text(pieces)
