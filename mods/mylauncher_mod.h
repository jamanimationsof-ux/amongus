/*
 * mylauncher_mod.h — интерфейс модов для Among Hosters (API версии 7).
 *
 * Мод — это одна библиотека .so на C. Положи этот файл рядом с исходником мода
 * (в папку mods/ репозитория) и подключи: #include "mylauncher_mod.h"
 *
 * ВАЖНО:
 *  - mylauncher_mod_init вызывается один раз при запуске игры;
 *  - mylauncher_mod_tick вызывается примерно 10 раз в секунду из ОТДЕЛЬНОГО потока, не из главного потока игры.
 *    Здесь можно читать и писать поля объектов. Методы, которые работают с движком Unity (создание объектов,
 *    корутины, RPC и т.п.), отсюда вызывать нельзя: они могут молча не сработать;
 *  - mylauncher_mod_main_tick (необязательная) вызывается КАЖДЫЙ КАДР из главного потока игры (в лобби и в партии);
 *  - api->run_on_main(fn, arg) ставит функцию в очередь главного потока: так безопасно вызывать методы движка.
 *    arg должен жить долго (static или malloc), пока задача не выполнится;
 *  - любая ошибка в моде (обращение по нулевому указателю) роняет всю игру. Проверяй указатели.
 */
#ifndef MYLAUNCHER_MOD_H
#define MYLAUNCHER_MOD_H

#define ML_EXPORT __attribute__((visibility("default")))

typedef struct MlApi MlApi;
typedef void (*ml_task_fn)(const MlApi *api, void *arg);
typedef int (*ml_run_on_main_fn)(ml_task_fn fn, void *arg);
typedef int (*ml_hook_pre_fn)(const MlApi *api, void **args, void **ret);
typedef void (*ml_hook_post_fn)(const MlApi *api, void **args, void **ret);
typedef int (*ml_hook_method_fn)(const void *klass, const char *method, int argc, ml_hook_pre_fn pre, ml_hook_post_fn post);
typedef void *(*ml_string_new_fn)(const char *utf8);
typedef int (*ml_string_to_utf8_fn)(void *str, char *out, int cap);
typedef void (*ml_log_fn)(const char *msg);
typedef const void *(*ml_find_class_fn)(const char *ns, const char *name);
typedef const void *(*ml_find_field_fn)(const void *klass, const char *name);
typedef int (*ml_field_offset_fn)(const void *field);
typedef void *(*ml_get_static_object_fn)(const void *klass, const char *field_name);
typedef const void *(*ml_get_object_class_fn)(void *obj);
typedef const char *(*ml_class_name_fn)(const void *klass);
typedef const void *(*ml_find_method_fn)(const void *klass, const char *name, int argc);
typedef void *(*ml_invoke_fn)(const void *method, void *obj, void **args);
typedef void (*ml_dump_class_fn)(const void *klass);
typedef const char *(*ml_get_config_fn)(const char *key);
typedef int (*ml_get_static_int_fn)(const void *klass, const char *field_name, int *out);

/* Поля идут в таком порядке всегда: новые добавляются только в конец. Проверяй api->version. */
struct MlApi {
    int version;                              /* сейчас 7 */
    ml_log_fn log;                            /* записать строку в лог лаунчера */
    ml_find_class_fn find_class;              /* класс по пространству имён и имени; ns = "" для глобальных, ns = NULL для поиска по одному имени */
    ml_find_field_fn find_field;              /* поле класса по имени (ищет и в родителях) или NULL */
    ml_field_offset_fn field_offset;          /* положение поля внутри объекта в байтах, -1 если поля нет */
    ml_get_static_object_fn get_static_object;/* значение статического поля-ссылки, например Instance; NULL если пусто */
    ml_get_object_class_fn get_object_class;  /* настоящий класс объекта */
    ml_class_name_fn class_name;              /* имя класса */
    ml_find_method_fn find_method;            /* метод по имени и числу параметров (ищет и в родителях) */
    ml_invoke_fn invoke;                      /* вызов метода: obj = NULL для статических, args = массив УКАЗАТЕЛЕЙ на значения */
    ml_dump_class_fn dump_class;              /* вывести в лог поля и методы класса (для исследования) */
    ml_get_config_fn get_config;              /* значение «ключ=значение» из файлов .cfg, или NULL */
    ml_get_static_int_fn get_static_int;      /* числовое статическое поле, в том числе значение enum; возвращает 1 если найдено */
    ml_run_on_main_fn run_on_main;            /* v6: выполнить функцию fn(api, arg) в ГЛАВНОМ потоке игры при ближайшем кадре; 1 = принято, 0 = недоступно */
    ml_hook_method_fn hook_method;            /* v7: перехват метода игры; возвращает номер перехвата или -1 */
    ml_string_new_fn string_new;              /* v7: создать строку игры из UTF-8 */
    ml_string_to_utf8_fn string_to_utf8;      /* v7: прочитать строку игры (аргумент метода, поле) как UTF-8 */
};

/*
 * Обязательная функция мода:
 *   ML_EXPORT void mylauncher_mod_init(const MlApi *api) { ... }
 * Необязательные (регулярные вызовы):
 *   ML_EXPORT void mylauncher_mod_tick(const MlApi *api) { ... }       // фоновый поток, ~10 раз в секунду
 *   ML_EXPORT void mylauncher_mod_main_tick(const MlApi *api) { ... }  // главный поток, каждый кадр
 *
 * Перехват метода (v7):
 *   int pre(const MlApi *api, void **args, void **ret)  — вызывается ПЕРЕД оригиналом.
 *       args[0] — this (для статических методов — первый аргумент), дальше аргументы по порядку.
 *       Верни 1, чтобы НЕ вызывать оригинал (тогда в *ret положи результат), или 0, чтобы выполнить его.
 *       Можно менять args[...]: оригинал получит изменённые значения.
 *   void post(const MlApi *api, void **args, void **ret) — вызывается ПОСЛЕ оригинала, можно изменить *ret.
 *   Ограничения: до 6 аргументов, только целые числа, указатели, bool и enum. Методы с дробными (float)
 *   аргументами или результатом перехватывать нельзя. Метод должен вызываться только из главного потока
 *   игры (так устроено почти всё: Update, RPC, чат, убийства). Всего доступно 16 перехватов на все моды.
 *   Не вызывай сам перехваченный метод из pre/post: оригинал уже обработан загрузчиком.
 *   Пример: api->hook_method(api->find_class("", "PlayerControl"), "CheckMurder", 1, my_pre, 0);
 *
 * Памятка по данным игры (IL2CPP):
 *  - field_offset возвращает смещение от НАЧАЛА объекта (заголовок уже учтён):
 *        float *speed = (float *)((char *)obj + offset);
 *  - размеры: float и int = 4 байта, bool = 1 байт, ссылка на объект = 8 байт;
 *  - поле, являющееся свойством, называется "<Имя>k__BackingField";
 *  - статические «единственные экземпляры» чаще всего называются Instance или <Instance>k__BackingField;
 *  - аргументы invoke передаются указателями: для int x — &x, для bool — указатель на байт.
 */
#endif
