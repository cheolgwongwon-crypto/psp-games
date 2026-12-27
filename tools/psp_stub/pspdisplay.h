/* tools/psp_stub/pspdisplay.h - host-side stub (see psp_runtime.c) */
#ifndef DERBY_PSP_STUB_DISPLAY_H
#define DERBY_PSP_STUB_DISPLAY_H

#define PSP_DISPLAY_PIXEL_FORMAT_565  0
#define PSP_DISPLAY_PIXEL_FORMAT_5551 1
#define PSP_DISPLAY_PIXEL_FORMAT_4444 2
#define PSP_DISPLAY_PIXEL_FORMAT_8888 3

#define PSP_DISPLAY_SETBUF_NEXTHSYNC  0
#define PSP_DISPLAY_SETBUF_NEXTVSYNC  1
#define PSP_DISPLAY_SETBUF_NEXTFRAME  PSP_DISPLAY_SETBUF_NEXTVSYNC

int sceDisplaySetMode(int mode, int width, int height);
int sceDisplaySetFrameBuf(void *topaddr, int bufferwidth, int pixelformat, int sync);
int sceDisplayWaitVblankStart(void);

#endif /* DERBY_PSP_STUB_DISPLAY_H */
