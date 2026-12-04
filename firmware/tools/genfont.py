# Generuje src/lcd_font_data.h – znaky so slovenskou diakritikou pre 5x7 písmo
import sys
F=open(sys.argv[1],'rb').read()[2:]
def base(ch):
    i=ord(ch); return list(F[i*5:i*5+5])+[0]
AC={ # (col,row) row 0..7 cell, negative = nad bunkou
 'acute_l':[(3,0),(2,1)], 'caron_l':[(1,0),(3,0),(2,1)], 'uml_l':[(1,0),(3,0)],
 'circ_l':[(2,0),(1,1),(3,1)], 'ring_l':[(1,-1),(2,-1),(3,-1),(1,0),(3,0),(1,1),(2,1),(3,1)],
 'acute_u':[(3,-2),(2,-1)], 'caron_u':[(1,-2),(3,-2),(2,-1)], 'uml_u':[(1,-1),(3,-1)],
 'circ_u':[(2,-2),(1,-1),(3,-1)], 'ring_u':[(1,-2),(2,-2),(3,-2),(1,-1),(3,-1)],
}
# znak: (základ, akcent, extra pixely, odstrániť pixely)
G={
 'á':('a','acute_l'),'ä':('a','uml_l'),'č':('c','caron_l'),'ď':('d',None,[(5,0),(5,1)]),
 'é':('e','acute_l'),'ě':('e','caron_l'),'í':('i','acute_l',[],[(2,0)]),'ĺ':('l','acute_u'),
 'ľ':('l',None,[(4,0),(4,1)]),'ň':('n','caron_l'),'ó':('o','acute_l'),'ô':('o','circ_l'),
 'ö':('o','uml_l'),'ŕ':('r','acute_l'),'ř':('r','caron_l'),'š':('s','caron_l'),
 'ť':('t',None,[(3,0),(3,1)]),'ú':('u','acute_l'),'ů':('u','ring_l'),'ü':('u','uml_l'),
 'ý':('y','acute_l'),'ž':('z','caron_l'),
 'Á':('A','acute_u'),'Ä':('A','uml_u'),'Č':('C','caron_u'),'Ď':('D','caron_u'),
 'É':('E','acute_u'),'Ě':('E','caron_u'),'Í':('I','acute_u'),'Ĺ':('L','acute_u'),
 'Ľ':('L',None,[(3,0),(3,1)]),'Ň':('N','caron_u'),'Ó':('O','acute_u'),'Ô':('O','circ_u'),
 'Ö':('O','uml_u'),'Ŕ':('R','acute_u'),'Ř':('R','caron_u'),'Š':('S','caron_u'),
 'Ť':('T','caron_u'),'Ú':('U','acute_u'),'Ů':('U','ring_u'),'Ü':('U','uml_u'),
 'Ý':('Y','acute_u'),'Ž':('Z','caron_u'),
}
TOP=2  # riadky nad bunkou
out=[]
for ch,spec in G.items():
    b,acc=spec[0],spec[1]; extra=spec[2] if len(spec)>2 else []; rem=spec[3] if len(spec)>3 else []
    cols=[c<<TOP for c in base(b)]
    for (c,r) in rem: cols[c]&=~(1<<(r+TOP))
    for (c,r) in (AC[acc] if acc else [])+extra: cols[c]|=1<<(r+TOP)
    out.append((ord(ch),ch,cols))
with open(sys.argv[2],'w',encoding='utf-8') as f:
    f.write('// Vygenerované nástrojom genfont.py – 5x7 písmo Adafruit GFX + slovenská diakritika\n')
    f.write('// Stĺpce: bit 0 = riadok -%d (nad znakom), bit %d = horný riadok bežného znaku\n'%(TOP,TOP))
    f.write('#pragma once\n#include <stdint.h>\n')
    f.write('#define LCD_FONT_TOP %d\n#define LCD_FONT_FIRST 0x80\n#define LCD_FONT_COUNT %d\n'%(TOP,len(out)))
    f.write('static const uint16_t kLcdCp[LCD_FONT_COUNT] = {\n')
    f.write(',\n'.join('  0x%04X /* %s */'%(cp,ch) for cp,ch,_ in out)+'\n};\n')
    f.write('static const uint16_t kLcdGlyph[LCD_FONT_COUNT][6] = {\n')
    f.write('\n'.join('  {'+','.join('0x%03X'%c for c in cols)+'},  // %s'%ch for _,ch,cols in out)+'\n};\n')
print(len(out))
