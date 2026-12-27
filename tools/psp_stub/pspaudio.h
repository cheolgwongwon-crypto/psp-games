/* tools/psp_stub/pspaudio.h - host-side stub (see psp_runtime.c) */
#ifndef DERBY_PSP_STUB_AUDIO_H
#define DERBY_PSP_STUB_AUDIO_H

#define PSP_AUDIO_VOLUME_MAX    0x8000
#define PSP_AUDIO_NEXT_CHANNEL  (-1)

enum PspAudioFormats {
    PSP_AUDIO_FORMAT_STEREO = 0,
    PSP_AUDIO_FORMAT_MONO   = 0x10
};

int sceAudioChReserve(int channel, int samplecount, int format);
int sceAudioChRelease(int channel);
int sceAudioOutputPannedBlocking(int channel, int leftvol, int rightvol, void *buf);

#endif /* DERBY_PSP_STUB_AUDIO_H */
