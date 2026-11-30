with open('src/main.c', 'r') as f:
    content = f.read()

# Replace vglInitExtended call with checked version
old = '    vglInitExtended(0, 960, 544, 0x1800000, SCE_GXM_MULTISAMPLE_NONE);\n    vglWaitVblankStart(GL_TRUE);'
new = '''    if (!vglInitExtended(0, 960, 544, 0x1800000, SCE_GXM_MULTISAMPLE_NONE)) {
        sceKernelExitProcess(1);
        return 1;
    }
    vglWaitVblankStart(GL_TRUE);'''

content = content.replace(old, new)

# Move game_init AFTER vglInit - already is, but add a simple green screen before game_init
old2 = '    game_init(g);'
new2 = '''    // Flash green to confirm we reached game_init
    glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    vglSwapBuffers(GL_FALSE);
    sceKernelDelayThread(500000);
    game_init(g);'''

content = content.replace(old2, new2)

with open('src/main.c', 'w') as f:
    f.write(content)
print("Done!")
