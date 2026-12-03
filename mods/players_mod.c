/*
 * Пробный мод для проверки всего пути «исходник -> .so -> лаунчер -> игра».
 * Каждый раз, когда число игроков в комнате меняется, пишет его в лог.
 */
#include "mylauncher_mod.h"
#include <stdio.h>

static const void *g_playerControl = 0;
static int g_lastCount = -1;

ML_EXPORT void mylauncher_mod_init(const MlApi *api) {
    api->log("players mod: запущен");
    g_playerControl = api->find_class("", "PlayerControl");
    if (g_playerControl == 0) api->log("players mod: класс PlayerControl не найден");
}

ML_EXPORT void mylauncher_mod_tick(const MlApi *api) {
    if (g_playerControl == 0) return;

    /* AllPlayerControls это List<PlayerControl>; число элементов лежит в поле _size */
    void *list = api->get_static_object(g_playerControl, "AllPlayerControls");
    if (list == 0) return;
    const void *listClass = api->get_object_class(list);
    const void *fSize = api->find_field(listClass, "_size");
    if (fSize == 0) return;

    int count = *(int *) ((char *) list + api->field_offset(fSize));
    if (count < 0 || count > 100 || count == g_lastCount) return;
    g_lastCount = count;

    char buf[100];
    sprintf(buf, "players mod: игроков в комнате: %d", count);
    api->log(buf);
}
