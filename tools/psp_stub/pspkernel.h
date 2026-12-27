/*
 * tools/psp_stub/pspkernel.h - tiny host-side stand-in for the PSPSDK
 * headers, used ONLY so source/main_psp.c can be compiled, run and tested
 * on a PC (see psp_runtime.c).  It is never used for the real PSP build;
 * the prototypes and constants mirror the real pspdev/pspsdk headers.
 */
#ifndef DERBY_PSP_STUB_KERNEL_H
#define DERBY_PSP_STUB_KERNEL_H

#include <stdint.h>
#include <stddef.h>

typedef int SceUID;
typedef unsigned int SceSize;
typedef unsigned int SceUInt;
typedef int64_t SceInt64;

enum PspThreadAttributes {
    PSP_THREAD_ATTR_VFPU = 0x00004000,
    PSP_THREAD_ATTR_USER = (int)0x80000000
};

#define THREAD_ATTR_VFPU PSP_THREAD_ATTR_VFPU
#define THREAD_ATTR_USER PSP_THREAD_ATTR_USER

/* module / main-thread declarations are no-ops on the host */
#define PSP_MODULE_INFO(name, attributes, major_version, minor_version)
#define PSP_MAIN_THREAD_ATTR(attr)

typedef int (*SceKernelThreadEntry)(SceSize args, void *argp);
typedef int (*SceKernelCallbackFunction)(int arg1, int arg2, void *common);

SceUID sceKernelCreateThread(const char *name, SceKernelThreadEntry entry,
                             int initPriority, int stackSize, SceUInt attr, void *option);
int sceKernelStartThread(SceUID thid, SceSize arglen, void *argp);
int sceKernelExitThread(int status);
int sceKernelSleepThreadCB(void);
int sceKernelCreateCallback(const char *name, SceKernelCallbackFunction func, void *arg);
int sceKernelRegisterExitCallback(int cbid);
int sceKernelDelayThread(SceUInt delay);
void sceKernelExitGame(void);
unsigned int sceKernelGetSystemTimeLow(void);
SceInt64 sceKernelGetSystemTimeWide(void);
long sceKernelLibcTime(long *t);

#endif /* DERBY_PSP_STUB_KERNEL_H */
