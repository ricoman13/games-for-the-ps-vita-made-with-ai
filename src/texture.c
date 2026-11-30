#include "game.h"
#include <stdio.h>

static GLuint upload_rgba(unsigned char *data, int w, int h) {
    GLuint tid;
    glGenTextures(1, &tid);
    glBindTexture(GL_TEXTURE_2D, tid);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    return tid;
}

GLuint tex_load_raw(const char *path, int w, int h) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    int size = w * h * 4;
    unsigned char *buf = (unsigned char*)malloc(size);
    if (!buf) { fclose(f); return 0; }
    int rd = fread(buf, 1, size, f);
    fclose(f);
    if (rd != size) { free(buf); return 0; }
    GLuint tid = upload_rgba(buf, w, h);
    free(buf);
    return tid;
}

// Procedural ground texture: green/brown tiles
GLuint tex_gen_ground(void) {
    static unsigned char buf[64*64*4];
    for (int y=0; y<64; y++) {
        for (int x=0; x<64; x++) {
            int i = (y*64+x)*4;
            // Base green
            int noise = (x*7+y*13+x*y*3) & 0x1F;
            if ((x+y)%8 < 2) {
                // Dirt path
                buf[i+0] = 110 + noise; buf[i+1] = 80+noise/2; buf[i+2] = 40; buf[i+3] = 255;
            } else {
                buf[i+0] = 40+noise/2; buf[i+1] = 110+noise;   buf[i+2] = 30; buf[i+3] = 255;
            }
        }
    }
    return upload_rgba(buf, 64, 64);
}

// Procedural dino texture: green with scales pattern
GLuint tex_gen_dino(void) {
    static unsigned char buf[64*64*4];
    for (int y=0; y<64; y++) {
        for (int x=0; x<64; x++) {
            int i = (y*64+x)*4;
            int scale_x = (x/4) % 2;
            int scale_y = (y/4) % 2;
            int on_line = ((x%4)==0) || ((y%4)==0);
            int noise   = (x*3+y*5) & 0x0F;
            if (on_line) {
                buf[i+0]=20; buf[i+1]=60+noise; buf[i+2]=20; buf[i+3]=255;
            } else if ((scale_x+scale_y)%2==0) {
                buf[i+0]=60+noise; buf[i+1]=100+noise; buf[i+2]=30; buf[i+3]=255;
            } else {
                buf[i+0]=45+noise; buf[i+1]=80+noise;  buf[i+2]=25; buf[i+3]=255;
            }
        }
    }
    return upload_rgba(buf, 64, 64);
}

// Procedural weapon texture: dark metallic
GLuint tex_gen_weapon(void) {
    static unsigned char buf[64*64*4];
    for (int y=0; y<64; y++) {
        for (int x=0; x<64; x++) {
            int i = (y*64+x)*4;
            int noise = (x*11+y*7) & 0x1F;
            int stripe = ((x+y*2)/8) % 2;
            if (stripe) {
                buf[i+0]=50+noise; buf[i+1]=50+noise; buf[i+2]=55+noise; buf[i+3]=255;
            } else {
                buf[i+0]=35+noise; buf[i+1]=35+noise; buf[i+2]=40+noise; buf[i+3]=255;
            }
        }
    }
    return upload_rgba(buf, 64, 64);
}

// HUD texture: solid white (used as font/icon atlas base)
GLuint tex_gen_hud(void) {
    static unsigned char buf[64*64*4];
    for (int i=0; i<64*64*4; i++) buf[i]=255;
    return upload_rgba(buf, 64, 64);
}
