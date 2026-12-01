#include "mixer.h"
#include "sys.h"
#include "util.h"

#include <pspctrl.h>
#include <pspdebug.h>
#include <pspkernel.h>
#include <unistd.h>

extern struct game_t game_p2;

static const char game_dir[] = "Game";
struct options_t g_options = {
    .screen_w = 480,
    .screen_h = 272,
    .start_xpos16 = -1,
    .start_ypos16 = -1,
    .jump_button = true,
};

static bool enter_app_directory(int argc, char *argv[])
{
    if (!argc || !argv[0]) return true;
    const char *slash = strrchr(argv[0], '/');
    if (!slash) return true;
    char directory[768];
    size_t length = (size_t)(slash - argv[0] + 1);
    if (length >= sizeof directory) return false;
    memcpy(directory, argv[0], length);
    directory[length] = '\0';
    return chdir(directory) == 0;
}

static const char *missing_resource(void)
{
    static const char *const required[] = {
        "MAP.SQZ", "MOTIF.SQZ", "ALLFONTS.SQZ", "SPRITES.SQZ",
        "FRONT.SQZ", "UNION.SQZ", "KEYB.SQZ",
    };
    for (size_t i = 0; i < sizeof required / sizeof required[0]; ++i) {
        FILE *file = fopen_nocase(game_dir, required[i]);
        if (!file) return required[i];
        fclose(file);
    }
    return NULL;
}

static void show_startup_error(const char *message, const char *file)
{
    pspDebugScreenInit();
    pspDebugScreenPrintf("Prehistorik 2 - PSP\n\n%s\n", message);
    if (file) pspDebugScreenPrintf("Game/%s\n\n", file);
    pspDebugScreenPrintf("\nX: volver al menu de PSP\n");
    for (;;) {
        SceCtrlData pad;
        if (sceCtrlPeekBufferPositive(&pad, 1) == 1 && (pad.Buttons & PSP_CTRL_CROSS))
            break;
        sceKernelDelayThread(16000);
    }
}

int main(int argc, char *argv[])
{
    if (!enter_app_directory(argc, argv)) {
        show_startup_error("No se pudo abrir la carpeta del EBOOT.", NULL);
        sceKernelExitGame();
        return 1;
    }
    const char *missing = missing_resource();
    if (missing) {
        show_startup_error("Faltan datos DOS.", missing);
        sceKernelExitGame();
        return 1;
    }

    g_sys.init();
    g_sys.set_screen_size(g_options.screen_w, g_options.screen_h, game_p2.name, 1, NULL, false);
    game_p2.res_init(game_dir, g_options.screen_w * g_options.screen_h);
    game_p2.snd_init();
    g_mix.init();
    game_p2.run();
    g_mix.fini();
    game_p2.snd_fini();
    game_p2.res_fini();
    g_sys.fini();
    return 0;
}
