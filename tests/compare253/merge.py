"""Amalgamate host checks to avoid recompiling the simulation for each probe."""
from pathlib import Path
import sys
here=Path(__file__).resolve().parent
sources={'manager':here/'manager.cpp','migrate':here/'migrate.cpp','control':here/'control.cpp',
         'waits':here.parent/'compare252_followup/ai_probe.cpp','hard':here.parent/'native_hard_campaign217.cpp',
         'fronts':here/'fronts.cpp'}
with Path(sys.argv[1]).open('w') as out:
    print('#define COMBINED253\n#include <iostream>\n#include <fstream>\n#include <filesystem>\n#include <set>\n#include "../native/runtime.cpp"',file=out)
    print((here/'checkpoint.h').read_text(),file=out)
    for key,src in sources.items():
        body=src.read_text().replace('#include "../native/runtime.cpp"','')
        if key=='hard':body=body.replace('auto normal=save_game(),legacy','auto normal=stable_save253(),legacy').replace('auto hard=save_game();','auto hard=stable_save253();')
        if key=='hard':body=body.rstrip()[:-1]+'return 0;\n}'
        print('namespace test_'+key+' {\n'+body+'\n}',file=out)
    print('int main(int n,char** v){if(n<2)return 2;',file=out)
    for key in sources:print('if(std::string(v[1])=="'+key+'")return test_'+key+'::main(n-1,v+1);',file=out)
    print('return 2;}',file=out)
