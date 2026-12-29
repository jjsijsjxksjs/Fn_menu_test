
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#include "plugin_common.h"
#include <orbis/Pad.h>
#include <orbis/UserService.h>

attr_public const char *g_pluginName = "FortniteMenu";
attr_public const char *g_pluginDesc = "Private Menu";
attr_public const char *g_pluginAuth = "Custom";
attr_public uint32_t g_pluginVersion = 0x00000100;

#define MENU_COMBO (ORBIS_PAD_BUTTON_R1 | ORBIS_PAD_BUTTON_SQUARE)

static volatile int running = 0;
static volatile int menu_open = 0;
static volatile int selected = 0;
static volatile int esp_enabled = 0;
static volatile int head_enabled = 0;

static int pad_handle = -1;
static pthread_t input_thread;
static int thread_started = 0;

static void *input_loop(void *arg)
{
    OrbisPadData pad;
    uint32_t previous = 0;
    int combo_latched = 0;

    (void)arg;
    memset(&pad, 0, sizeof(pad));

    while (running)
    {
        if (pad_handle >= 0 &&
            scePadReadState(pad_handle, &pad) == 0)
        {
            uint32_t buttons = pad.buttons;

            int combo =
                (buttons & MENU_COMBO) == MENU_COMBO;

            if (combo && !combo_latched)
            {
                menu_open = !menu_open;
                combo_latched = 1;
            }

            if (!combo)
                combo_latched = 0;

            if (menu_open)
            {
                if ((buttons & ORBIS_PAD_BUTTON_UP) &&
                    !(previous & ORBIS_PAD_BUTTON_UP))
                {
                    selected = (selected + 1) % 2;
                }

                if ((buttons & ORBIS_PAD_BUTTON_DOWN) &&
                    !(previous & ORBIS_PAD_BUTTON_DOWN))
                {
                    selected = (selected + 1) % 2;
                }

                if ((buttons & ORBIS_PAD_BUTTON_CROSS) &&
                    !(previous & ORBIS_PAD_BUTTON_CROSS))
                {
                    if (selected == 0)
                        esp_enabled = !esp_enabled;
                    else
                        head_enabled = !head_enabled;
                }

                if ((buttons & ORBIS_PAD_BUTTON_CIRCLE) &&
                    !(previous & ORBIS_PAD_BUTTON_CIRCLE))
                {
                    menu_open = 0;
                }
            }

            previous = buttons;
        }

        usleep(16000);
    }

    return NULL;
}

int32_t attr_public plugin_load(int32_t argc, const char *argv[])
{
    int user_id = -1;
    int ret;

    (void)argc;
    (void)argv;

    ret = sceUserServiceInitialize(NULL);
    if (ret != 0 && ret != 0x80960002)
        return ret;

    ret = sceUserServiceGetInitialUser(&user_id);
    if (ret != 0)
        return ret;

    pad_handle = scePadOpen(
        user_id,
        ORBIS_PAD_PORT_TYPE_STANDARD,
        0,
        NULL
    );

    if (pad_handle < 0)
        return pad_handle;

    running = 1;

    ret = pthread_create(
        &input_thread,
        NULL,
        input_loop,
        NULL
    );

    if (ret != 0)
    {
        running = 0;
        scePadClose(pad_handle);
        pad_handle = -1;
        return ret;
    }

    thread_started = 1;

    NotifyStatic(TEX_ICON_SYSTEM, "FortniteMenu loaded");

    return 0;
}

int32_t attr_public plugin_unload(int32_t argc, const char *argv[])
{
    (void)argc;
    (void)argv;

    running = 0;

    if (thread_started)
    {
        pthread_join(input_thread, NULL);
        thread_started = 0;
    }

    if (pad_handle >= 0)
    {
        scePadClose(pad_handle);
        pad_handle = -1;
    }

    return 0;
}

s32 attr_module_hidden module_start(s64 argc, const void *args)
{
    return 0;
}

s32 attr_module_hidden module_stop(s64 argc, const void *args)
{
    return 0;
}
