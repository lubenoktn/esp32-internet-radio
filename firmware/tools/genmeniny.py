import json,sys
d=json.load(open(sys.argv[1],encoding='utf-8'))
out=['// Vygenerované – oficiálny slovenský menný kalendár (Kalendárová komisia MK SR)',
     '// Index = deň v (prestupnom) roku 0..365. Prázdny reťazec = bez mena (sviatok).',
     '#pragma once','static const char* const kNames[366] = {']
import calendar
for m in range(1,13):
    for dd in range(1,calendar.monthrange(2024,m)[1]+1):
        n=", ".join(d.get(f"{m}-{dd}",[]))
        out.append('  "%s",  // %d.%d.'%(n,dd,m))
out.append('};')
open(sys.argv[2],'w',encoding='utf-8').write("\n".join(out)+"\n")
