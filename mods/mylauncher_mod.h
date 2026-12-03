/*
 * mylauncher_mod.h — интерфейс модов для Among Hosters (API версии 5).
 *
 * Мод — это одна библиотека .so на C. Положи этот файл рядом с исходником мода
 * (в папку mods/ репозитория) и подключи: #include "mylauncher_mod.h"
 *
 * ВАЖНО:
 *  - mylauncher_mod_init вызывается один раз при запуске игры;
 *  - mylauncher_mod_tick вызывается примерно 10 раз в секунду из ОТДЕЛЬНОГО потока, не из главного потока игры.
 *    Поэтому: можно читать и писать поля объектов и вызывать чисто «данные-логика» методы игры;
 *    нельзя полагаться на методы, которые работают с движком Unity (создание объектов, корутины и т.п.):
 *    они могут молча не сработать;
 *  - любая ошибка в моде (обращение по нулевому указателю) роняет всю игру. Проверяй указатели.
 */
#ifndef MYLAUNCHER_MOD_H
#define MYLAUNCHER_MOD_H

#define ML_EXPORT __attribute__((visibility("default")))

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
typedef struct {
    int version;                              /* сейчас 5 */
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
} MlApi;

/*
 * Обязательная функция мода:
 *   ML_EXPORT void mylauncher_mod_init(const MlApi *api) { ... }
 * Необязательная (регулярный вызов):
 *   ML_EXPORT void mylauncher_mod_tick(const MlApi *api) { ... }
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
