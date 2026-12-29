
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#include "plugin_common.h"
#include <orbis/Pad.h>
#include <orbis/UserService.h>

attr_public const char *g_pluginName = "FortniteMenu";
attr_public const char *g_pluginDesc = "Private Offline Menu";
attr_public const char *g_pluginAuth = "Custom";
attr_public uint32_t g_pluginVersion = 0x00000100;

#define MENU_BUTTON_COMBO (SCE_PAD_BUTTON_R1 | SCE_PAD_BUTTON_SQUARE)

static volatile int g_running = 0;
static volatile int g_menu_open = 0;
static volatile int g_selected = 0;
static volatile int g_esp_enabled = 0;
static volatile int g_head_enabled = 0;

static int g_pad_handle = -1;

static void menu_input_thread(void)
{
    ScePadData pad;
    uint32_t previous = 0;
    int combo_latched = 0;

    memset(&pad, 0, sizeof(pad));

    while (g_running)
    {
        if (g_pad_handle >= 0 &&
            scePadReadState(g_pad_handle, &pad) == 0)
        {
            uint32_t buttons = pad.buttons;

            int combo_down =
                (buttons & MENU_BUTTON_COMBO) == MENU_BUTTON_COMBO;

            if (combo_down && !combo_latched)
            {
                g_menu_open = !g_menu_open;
                combo_latched = 1;
            }

            if (!combo_down)
                combo_latched = 0;

            if (g_menu_open)
            {
                if ((buttons & SCE_PAD_BUTTON_UP) &&
                    !(previous & SCE_PAD_BUTTON_UP))
                {
                    g_selected = (g_selected + 1) % 2;
                }

                if ((buttons & SCE_PAD_BUTTON_DOWN) &&
                    !(previous & SCE_PAD_BUTTON_DOWN))
                {
                    g_selected = (g_selected + 1) % 2;
                }

                if ((buttons & SCE_PAD_BUTTON_CROSS) &&
                    !(previous & SCE_PAD_BUTTON_CROSS))
                {
                    if (g_selected == 0)
                        g_esp_enabled = !g_esp_enabled;
                    else
                        g_head_enabled = !g_head_enabled;
                }

                if ((buttons & SCE_PAD_BUTTON_CIRCLE) &&
                    !(previous & SCE_PAD_BUTTON_CIRCLE))
                {
                    g_menu_open = 0;
                }
            }

            previous = buttons;
        }

        usleep(16000);
    }
}

int32_t attr_public plugin_load(int32_t argc, const char *argv[])
{
    int user_id = -1;

    final_printf("[FortniteMenu] Loading plugin\n");

    if (sceUserServiceInitialize(NULL) == 0 &&
        sceUserServiceGetInitialUser(&user_id) == 0)
    {
        g_pad_handle = scePadOpen(user_id, SCE_PAD_PORT_TYPE_STANDARD,
                                  0, NULL);
    }

    if (g_pad_handle < 0)
    {
        final_printf("[FortniteMenu] Could not open controller\n");
        return -1;
    }

    g_running = 1;

    ScePthread thread;
    ScePthreadAttr attr;

    scePthreadAttrInit(&attr);
    scePthreadAttrSetdetachstate(&attr, SCE_PTHREAD_CREATE_JOINABLE);

    int result = scePthreadCreate(
        &thread, &attr, (void *(*)(void *))menu_input_thread,
        NULL, "FortniteMenuInput"
    );

    scePthreadAttrDestroy(&attr);

    if (result != 0)
    {
        g_running = 0;
        scePadClose(g_pad_handle);
        g_pad_handle = -1;
        return result;
    }

    NotifyStatic(TEX_ICON_SYSTEM, "FortniteMenu loaded");
    return 0;
}

int32_t attr_public plugin_unload(int32_t argc, const char *argv[])
{
    g_running = 0;

    if (g_pad_handle >= 0)
    {
        scePadClose(g_pad_handle);
        g_pad_handle = -1;
    }

    final_printf("[FortniteMenu] Plugin unloaded\n");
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
