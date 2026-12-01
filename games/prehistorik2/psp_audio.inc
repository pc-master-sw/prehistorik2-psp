enum { OUTPUT_FRAMES = 1024, INPUT_FRAMES = OUTPUT_FRAMES / 2 };

static sys_audio_cb audio_mix;
static void *audio_context;
static SceUID audio_lock = -1, audio_thread = -1;
static int audio_channel = -1;
static volatile bool audio_stopping;
static _Alignas(64) int16_t mono[INPUT_FRAMES], stereo[OUTPUT_FRAMES * 2];

static void psp_lock_audio(void)
{
    if (audio_lock >= 0) sceKernelWaitSema(audio_lock, 1, NULL);
}

static void psp_unlock_audio(void)
{
    if (audio_lock >= 0) sceKernelSignalSema(audio_lock, 1);
}

static int play_audio(SceSize size, void *argument)
{
    (void)size;
    (void)argument;
    while (!audio_stopping) {
        psp_lock_audio();
        audio_mix(audio_context, (uint8_t *)mono, sizeof mono);
        psp_unlock_audio();
        /* The game mixer supplies 22050 Hz mono. PSP outputs 44100 Hz stereo. */
        for (unsigned i = 0; i < INPUT_FRAMES; ++i) {
            stereo[i * 4] = stereo[i * 4 + 1] = stereo[i * 4 + 2] = stereo[i * 4 + 3] = mono[i];
        }
        if (sceAudioOutputBlocking(audio_channel, PSP_AUDIO_VOLUME_MAX, stereo) < 0) break;
    }
    return 0;
}

static void psp_stop_audio(void)
{
    audio_stopping = true;
    if (audio_thread >= 0) {
        sceKernelWaitThreadEnd(audio_thread, NULL);
        sceKernelDeleteThread(audio_thread);
        audio_thread = -1;
    }
    if (audio_channel >= 0) {
        sceAudioChRelease(audio_channel);
        audio_channel = -1;
    }
    if (audio_lock >= 0) {
        sceKernelDeleteSema(audio_lock);
        audio_lock = -1;
    }
}

static void psp_start_audio(sys_audio_cb callback, void *context)
{
    audio_mix = callback;
    audio_context = context;
    audio_stopping = false;
    audio_channel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, OUTPUT_FRAMES, PSP_AUDIO_FORMAT_STEREO);
    audio_lock = sceKernelCreateSema("pre2_audio_lock", 0, 1, 1, NULL);
    if (audio_channel >= 0 && audio_lock >= 0) {
        audio_thread = sceKernelCreateThread("pre2_audio", play_audio, 0x12, 8192, THREAD_ATTR_USER, NULL);
        if (audio_thread >= 0) {
            if (sceKernelStartThread(audio_thread, 0, NULL) == 0) return;
            sceKernelDeleteThread(audio_thread);
            audio_thread = -1;
        }
    }
    psp_stop_audio();
}
