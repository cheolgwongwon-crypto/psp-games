/* tools/psp_stub/pspctrl.h - host-side stub (see psp_runtime.c) */
#ifndef DERBY_PSP_STUB_CTRL_H
#define DERBY_PSP_STUB_CTRL_H

enum PspCtrlButtons {
    PSP_CTRL_SELECT   = 0x000001,
    PSP_CTRL_START    = 0x000008,
    PSP_CTRL_UP       = 0x000010,
    PSP_CTRL_RIGHT    = 0x000020,
    PSP_CTRL_DOWN     = 0x000040,
    PSP_CTRL_LEFT     = 0x000080,
    PSP_CTRL_LTRIGGER = 0x000100,
    PSP_CTRL_RTRIGGER = 0x000200,
    PSP_CTRL_TRIANGLE = 0x001000,
    PSP_CTRL_CIRCLE   = 0x002000,
    PSP_CTRL_CROSS    = 0x004000,
    PSP_CTRL_SQUARE   = 0x008000
};

enum PspCtrlMode {
    PSP_CTRL_MODE_DIGITAL = 0,
    PSP_CTRL_MODE_ANALOG  = 1
};

typedef struct SceCtrlData {
    unsigned int TimeStamp;
    unsigned int Buttons;
    unsigned char Lx, Ly;
    unsigned char Rsrv[6];
} SceCtrlData;

int sceCtrlSetSamplingCycle(int cycle);
int sceCtrlSetSamplingMode(int mode);
int sceCtrlReadBufferPositive(SceCtrlData *pad_data, int count);

#endif /* DERBY_PSP_STUB_CTRL_H */
