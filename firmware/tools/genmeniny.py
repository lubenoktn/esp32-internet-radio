# Generuje tabuľku menín (366 dní) pre namedays.cpp
#   python genmeniny.py meniny-sk.json ../src/calendar_data.h kNamesSk "slovenský menný kalendár"
#   python genmeniny.py names.json      ../src/calendar_data_cz.h kNamesCz "český kalendář jmen"
# JSON: kľúč "M-D" alebo "MM-DD", hodnota meno alebo zoznam mien.
import json,sys,calendar
d=json.load(open(sys.argv[1],encoding='utf-8'))
var=sys.argv[3] if len(sys.argv)>3 else 'kNames'
desc=sys.argv[4] if len(sys.argv)>4 else 'menný kalendár'
def get(m,dd):
    v=d.get(f"{m}-{dd}", d.get(f"{m:02}-{dd:02}", []))
    return [v] if isinstance(v,str) else v
out=['// Vygenerované nástrojom tools/genmeniny.py – '+desc,
     '// Index = deň v (prestupnom) roku 0..365. Prázdny reťazec = bez mena (sviatok).',
     '#pragma once','static const char* const %s[366] = {'%var]
for m in range(1,13):
    for dd in range(1,calendar.monthrange(2024,m)[1]+1):
        out.append('  "%s",  // %d.%d.'%(", ".join(get(m,dd)),dd,m))
out.append('};')
open(sys.argv[2],'w',encoding='utf-8').write("\n".join(out)+"\n")
