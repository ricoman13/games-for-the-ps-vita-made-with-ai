with open('src/main.c', 'r') as f:
    content = f.read()

# Add null check after malloc
old = '    Game *g = (Game*)malloc(sizeof(Game));\n    memset(g, 0, sizeof(Game));'
new = '''    Game *g = (Game*)malloc(sizeof(Game));
    if (!g) {
        // malloc failed - show red screen
        glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        vglSwapBuffers(GL_FALSE);
        sceKernelDelayThread(2000000);
        sceKernelExitProcess(1);
        return 1;
    }
    memset(g, 0, sizeof(Game));'''

content = content.replace(old, new)

with open('src/main.c', 'w') as f:
    f.write(content)

cat > src/main_patch3.py << 'EOF'
with open('src/main.c', 'r') as f:
    content = f.read()

# Add null check after malloc
old = '    Game *g = (Game*)malloc(sizeof(Game));\n    memset(g, 0, sizeof(Game));'
new = '''    Game *g = (Game*)malloc(sizeof(Game));
    if (!g) {
        // malloc failed - show red screen
        glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        vglSwapBuffers(GL_FALSE);
        sceKernelDelayThread(2000000);
        sceKernelExitProcess(1);
        return 1;
    }
    memset(g, 0, sizeof(Game));'''

content = content.replace(old, new)

with open('src/main.c', 'w') as f:
    f.write(content)


cd /c/Users/ricca/.zenflow/worktrees/jurassic2/dinoscapesed -i 's/#define MAX_VERTS      8192/#define MAX_VERTS      2048/' include/game.h
sed -i 's/#define MAX_TRIS       4096/#define MAX_TRIS       1024/' include/game.h
grep "MAX_VERTS\|MAX_TRIS" include/game.h




cd /c/Users/ricca/.zenflow/worktrees/jurassic2/dinoscapecd /c/Users/ricca/.zenflow/worktrees/jurassic2/dinoscape
cat > src/main_patch3.py << 'EOF'
with open('src/main.c', 'r') as f:
    content = f.read()

# Add null check after malloc
old = '    Game *g = (Game*)malloc(sizeof(Game));\n    memset(g, 0, sizeof(Game));'
new = '''    Game *g = (Game*)malloc(sizeof(Game));
    if (!g) {
        // malloc failed - show red screen
        glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        vglSwapBuffers(GL_FALSE);
        sceKernelDelayThread(2000000);
        sceKernelExitProcess(1);
        return 1;
    }
    memset(g, 0, sizeof(Game));'''

content = content.replace(old, new)

with open('src/main.c', 'w') as f:
    f.write(content)
print("Done!")
