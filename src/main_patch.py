import re

with open('src/main.c', 'r') as f:
    content = f.read()

# Add sysmodule include
content = content.replace(
    '#include <psp2/kernel/processmgr.h>',
    '#include <psp2/kernel/processmgr.h>\n#include <psp2/sysmodule.h>'
)

# Load ShaccCg module before vglInit
content = content.replace(
    '    // Init vitaGL\n    vglInitExtended',
    '    // Init vitaGL\n    sceSysmoduleLoadModule(SCE_SYSMODULE_SHACCCG);\n    vglInitExtended'
)

with open('src/main.c', 'w') as f:
    f.write(content)

print("Done!")
