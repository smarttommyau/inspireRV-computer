#ifndef MANAGER_INTERNAL_H
#define MANAGER_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>
#include <limits.h>

#define MAX_ITEMS 128
#define MAX_NAME 128
#define BUILD_LOG_LIMIT 6000

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} string_buffer;

typedef struct {
    char *names[MAX_ITEMS];
    size_t count;
} name_list;

typedef struct {
    char name[MAX_NAME];
    char template_name[MAX_NAME];
    char loop_name[MAX_NAME];
    size_t loop_index;
    const name_list *modules;
    const name_list *required_hardware;
    const name_list *applied_hardware;
} render_context;

extern char repository_root[PATH_MAX];
extern char manager_error[1024];

void fail(const char *message);
void buffer_init(string_buffer *buffer);
void buffer_append_n(string_buffer *buffer, const char *text, size_t length);
void buffer_append(string_buffer *buffer, const char *text);
char *buffer_take(string_buffer *buffer);
char *read_file(const char *path, size_t *length);
bool safe_name(const char *name);
bool list_has(const name_list *list, const char *name);
bool append_path(char *output, size_t capacity, const char *a, const char *b);
void trim(char *text);
char *module_source(const char *module_name);
bool module_exists(const char *name);

char *template_render_text(const char *input, const render_context *context);

#endif
