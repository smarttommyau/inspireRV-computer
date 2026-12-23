#define _POSIX_C_SOURCE 200809L

#include "manager_internal.h"
#include "project_builder.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <unistd.h>

#define SERVER_PORT 8765
#define MAX_REQUEST (1024 * 1024)

char repository_root[PATH_MAX] = ".";
char manager_error[1024];
static name_list active_modules;
static name_list active_required_hardware;
static name_list active_applied_hardware;

static bool generate_project(const char *project_name, const char *template_name,
    const char *module_csv, const char *hardware_csv, bool overwrite,
    char *output_path, size_t output_size);

void fail(const char *message) {
    if (manager_error[0] == '\0') {
        snprintf(manager_error, sizeof(manager_error), "%s", message);
    }
}

void buffer_init(string_buffer *buffer) {
    buffer->capacity = 1024;
    buffer->length = 0;
    buffer->data = malloc(buffer->capacity);
    if (!buffer->data) {
        fail("Out of memory");
        return;
    }
    buffer->data[0] = '\0';
}

void buffer_append_n(string_buffer *buffer, const char *text, size_t length) {
    if (!buffer->data) return;
    if (buffer->length + length + 1 > buffer->capacity) {
        size_t capacity = buffer->capacity;
        while (capacity < buffer->length + length + 1) capacity *= 2;
        char *data = realloc(buffer->data, capacity);
        if (!data) {
            fail("Out of memory");
            return;
        }
        buffer->data = data;
        buffer->capacity = capacity;
    }
    memcpy(buffer->data + buffer->length, text, length);
    buffer->length += length;
    buffer->data[buffer->length] = '\0';
}

void buffer_append(string_buffer *buffer, const char *text) {
    buffer_append_n(buffer, text, strlen(text));
}

char *buffer_take(string_buffer *buffer) {
    char *data = buffer->data;
    buffer->data = NULL;
    buffer->length = buffer->capacity = 0;
    return data;
}

char *read_file(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    if (!file) return NULL;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    long size = ftell(file);
    if (size < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    char *data = malloc((size_t)size + 1);
    if (!data) {
        fclose(file);
        fail("Out of memory");
        return NULL;
    }
    size_t read_size = fread(data, 1, (size_t)size, file);
    fclose(file);
    if (read_size != (size_t)size) {
        free(data);
        return NULL;
    }
    data[read_size] = '\0';
    if (length) *length = read_size;
    return data;
}

static bool write_file(const char *path, const char *data, size_t length) {
    FILE *file = fopen(path, "wb");
    if (!file) {
        snprintf(manager_error, sizeof(manager_error), "Cannot write %s: %s", path, strerror(errno));
        return false;
    }
    bool ok = fwrite(data, 1, length, file) == length;
    if (fclose(file) != 0) ok = false;
    if (!ok) {
        snprintf(manager_error, sizeof(manager_error), "Failed writing %s", path);
    }
    return ok;
}

static bool is_directory(const char *path) {
    struct stat status;
    return stat(path, &status) == 0 && S_ISDIR(status.st_mode);
}

static bool make_directories(const char *path) {
    char copy[PATH_MAX];
    if (strlen(path) >= sizeof(copy)) {
        fail("Path is too long");
        return false;
    }
    strcpy(copy, path);
    for (char *cursor = copy + 1; *cursor; cursor++) {
        if (*cursor == '/') {
            *cursor = '\0';
            if (mkdir(copy, 0755) != 0 && errno != EEXIST) {
                snprintf(manager_error, sizeof(manager_error),
                    "Cannot create %.850s: %.120s", copy, strerror(errno));
                return false;
            }
            *cursor = '/';
        }
    }
    if (mkdir(copy, 0755) != 0 && errno != EEXIST) {
        snprintf(manager_error, sizeof(manager_error),
            "Cannot create %.850s: %.120s", copy, strerror(errno));
        return false;
    }
    return true;
}

static bool remove_tree(const char *path) {
    struct stat status;
    if (lstat(path, &status) != 0) return errno == ENOENT;
    if (!S_ISDIR(status.st_mode)) {
        return unlink(path) == 0;
    }

    DIR *directory = opendir(path);
    if (!directory) return false;
    bool ok = true;
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        char child[PATH_MAX];
        if (!append_path(child, sizeof(child), path, entry->d_name) || !remove_tree(child)) ok = false;
    }
    if (closedir(directory) != 0) ok = false;
    if (rmdir(path) != 0) ok = false;
    return ok;
}

bool safe_name(const char *name) {
    if (!name || !*name || strlen(name) >= MAX_NAME) return false;
    for (const unsigned char *p = (const unsigned char *)name; *p; p++) {
        if (!isalnum(*p) && *p != '_' && *p != '-') return false;
    }
    return true;
}

static char *json_string_value(const char *json, const char *key) {
    char needle[160];
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    const char *cursor = strstr(json, needle);
    if (!cursor) return NULL;
    cursor += strlen(needle);
    while (isspace((unsigned char)*cursor)) cursor++;
    if (*cursor++ != ':') return NULL;
    while (isspace((unsigned char)*cursor)) cursor++;
    if (*cursor++ != '"') return NULL;
    string_buffer value;
    buffer_init(&value);
    while (*cursor && *cursor != '"') {
        if (*cursor == '\\' && cursor[1]) cursor++;
        buffer_append_n(&value, cursor++, 1);
    }
    return buffer_take(&value);
}

static void list_add(name_list *list, const char *name) {
    if (!name || !*name || list->count >= MAX_ITEMS) return;
    for (size_t i = 0; i < list->count; i++) {
        if (strcmp(list->names[i], name) == 0) return;
    }
    list->names[list->count] = strdup(name);
    if (list->names[list->count]) list->count++;
}

bool list_has(const name_list *list, const char *name) {
    for (size_t i = 0; i < list->count; i++) {
        if (strcmp(list->names[i], name) == 0) return true;
    }
    return false;
}

static void list_free(name_list *list) {
    for (size_t i = 0; i < list->count; i++) free(list->names[i]);
    list->count = 0;
}

static void json_string_array(const char *json, const char *key, name_list *list) {
    char needle[160];
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    const char *cursor = strstr(json, needle);
    if (!cursor) return;
    cursor = strchr(cursor + strlen(needle), ':');
    if (!cursor || !(cursor = strchr(cursor, '['))) return;
    cursor++;
    while (*cursor && *cursor != ']') {
        if (*cursor != '"') {
            cursor++;
            continue;
        }
        cursor++;
        string_buffer value;
        buffer_init(&value);
        while (*cursor && *cursor != '"') {
            if (*cursor == '\\' && cursor[1]) cursor++;
            buffer_append_n(&value, cursor++, 1);
        }
        list_add(list, value.data ? value.data : "");
        free(value.data);
        if (*cursor) cursor++;
    }
}

static void applicable_names(const char *json, name_list *list) {
    const char *cursor = strstr(json, "\"applicable_hardwares\"");
    if (!cursor || !(cursor = strchr(cursor, '{'))) return;
    int depth = 1;
    cursor++;
    while (*cursor && depth > 0) {
        if (*cursor == '"') {
            const char *start = ++cursor;
            while (*cursor && *cursor != '"') {
                if (*cursor == '\\' && cursor[1]) cursor++;
                cursor++;
            }
            size_t length = (size_t)(cursor - start);
            if (*cursor) cursor++;
            const char *after = cursor;
            while (isspace((unsigned char)*after)) after++;
            if (length < MAX_NAME && *after == ':') {
                after++;
                while (isspace((unsigned char)*after)) after++;
                if (*after == '{') {
                char key[MAX_NAME];
                memcpy(key, start, length);
                key[length] = '\0';
                list_add(list, key);
                }
            }
            continue;
        }
        if (*cursor == '{') depth++;
        else if (*cursor == '}') depth--;
        cursor++;
    }
}

bool append_path(char *output, size_t capacity, const char *a, const char *b) {
    int written = snprintf(output, capacity, "%s/%s", a, b);
    if (written < 0 || (size_t)written >= capacity) {
        fail("Path is too long");
        return false;
    }
    return true;
}

char *module_source(const char *module_name) {
    char path[PATH_MAX];
    char relative[PATH_MAX];
    snprintf(relative, sizeof(relative), "modules/%s/%s.c", module_name, module_name);
    if (!append_path(path, sizeof(path), repository_root, relative)) return NULL;
    size_t length = 0;
    char *source = read_file(path, &length);
    if (!source) {
        snprintf(manager_error, sizeof(manager_error), "Module source not found: %.980s", relative);
    }
    return source;
}

static bool copy_tree(const char *source, const char *destination,
    const render_context *context, bool render) {
    if (!make_directories(destination)) return false;
    DIR *directory = opendir(source);
    if (!directory) {
        snprintf(manager_error, sizeof(manager_error), "Cannot open directory %s: %s",
            source, strerror(errno));
        return false;
    }
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL && !manager_error[0]) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        char source_path[PATH_MAX];
        char destination_path[PATH_MAX];
        if (!append_path(source_path, sizeof(source_path), source, entry->d_name) ||
            !append_path(destination_path, sizeof(destination_path), destination, entry->d_name)) {
            break;
        }
        struct stat status;
        if (lstat(source_path, &status) != 0) {
            snprintf(manager_error, sizeof(manager_error), "Cannot inspect %.990s", source_path);
            break;
        }
        if (S_ISDIR(status.st_mode)) {
            if (!copy_tree(source_path, destination_path, context, render)) break;
            continue;
        }
        if (!S_ISREG(status.st_mode)) continue;
        if (render && strcmp(entry->d_name, "template.c") == 0 &&
            !append_path(destination_path, sizeof(destination_path), destination, "main.c")) {
            break;
        }

        size_t length = 0;
        char *data = read_file(source_path, &length);
        if (!data) {
            snprintf(manager_error, sizeof(manager_error), "Cannot read %.990s", source_path);
            break;
        }
        size_t output_length = length;
        char *output = data;
        bool text_file = memchr(data, '\0', length) == NULL;
        if (render && text_file) {
            output = template_render_text(data, context);
            free(data);
            if (!output) break;
            output_length = strlen(output);
        }
        size_t path_length = strlen(destination_path);
        if (path_length > 3 && strcmp(destination_path + path_length - 3, ".in") == 0) {
            destination_path[path_length - 3] = '\0';
        }
        if (!write_file(destination_path, output, output_length)) {
            free(output);
            break;
        }
        free(output);
    }
    closedir(directory);
    return manager_error[0] == '\0';
}

static bool write_module_entry_point(const char *module_directory,
    const char *module_name, const char *template_name) {
    char path[PATH_MAX];
    if (!append_path(path, sizeof(path), module_directory, "module_entry.c")) {
        return false;
    }
    FILE *file = fopen(path, "wb");
    if (!file) {
        snprintf(manager_error, sizeof(manager_error),
            "Cannot create module entry point for '%s': %s",
            module_name, strerror(errno));
        return false;
    }
    fprintf(file, "#define TEMPLATE_NAME %s\n",
        strcmp(template_name, "inspire3d-risc-v") == 0
            ? "inspire3d_risc_v" : "inspire_matrix");
    if (strcmp(template_name, "inspire3d-risc-v") == 0) {
        fputs(
            "#define INSPIRE3D_DISPLAY_HEADER_ONLY\n",
            file);
    }
    char entry_point[256];
    snprintf(entry_point, sizeof(entry_point),
        strcmp(template_name, "inspire3d-risc-v") == 0
            ? "module_%s_main" : "%s_main",
        module_name);
    fprintf(file,
        "#if __has_include(\"funconfig.h\")\n"
        "#include \"funconfig.h\"\n"
        "#endif\n"
        "#define main %s\n"
        "#include \"%s.c\"\n"
        "#undef main\n",
        entry_point, module_name);
    if (fclose(file) != 0) {
        snprintf(manager_error, sizeof(manager_error),
            "Cannot finish module entry point for '%s'", module_name);
        return false;
    }
    return true;
}

static bool directory_names(const char *path, name_list *names, bool require_metadata) {
    DIR *directory = opendir(path);
    if (!directory) {
        snprintf(manager_error, sizeof(manager_error), "Cannot list %.850s: %.120s",
            path, strerror(errno));
        return false;
    }
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL) {
        if (!safe_name(entry->d_name)) continue;
        char child[PATH_MAX];
        if (!append_path(child, sizeof(child), path, entry->d_name) || !is_directory(child)) continue;
        if (require_metadata) {
            char metadata[PATH_MAX];
            append_path(metadata, sizeof(metadata), child, "metadata.json");
            if (access(metadata, R_OK) != 0) continue;
        }
        list_add(names, entry->d_name);
    }
    closedir(directory);
    return true;
}

static char *read_metadata(const char *root, const char *kind, const char *name) {
    char kind_path[PATH_MAX], item_path[PATH_MAX], path[PATH_MAX];
    if (!append_path(kind_path, sizeof(kind_path), root, kind) ||
        !append_path(item_path, sizeof(item_path), kind_path, name) ||
        !append_path(path, sizeof(path), item_path, "metadata.json")) return NULL;
    return read_file(path, NULL);
}

static bool module_can_be_firmware_project(const char *name) {
    char modules_root[PATH_MAX], module_path[PATH_MAX], makefile_path[PATH_MAX];
    if (!append_path(modules_root, sizeof(modules_root), repository_root, "modules") ||
        !append_path(module_path, sizeof(module_path), modules_root, name) ||
        !append_path(makefile_path, sizeof(makefile_path), module_path, "Makefile")) return false;
    char *makefile = read_file(makefile_path, NULL);
    char *source = module_source(name);
    if (!makefile || !source) {
        free(makefile);
        free(source);
        manager_error[0] = '\0';
        return false;
    }

    bool has_target = false;
    char target_line[256];
    snprintf(target_line, sizeof(target_line), "TARGET := %s", name);
    char *line = makefile;
    while (*line) {
        char *end = strchr(line, '\n');
        size_t length = end ? (size_t)(end - line) : strlen(line);
        while (length && line[length - 1] == '\r') length--;
        if (length == strlen(target_line) && strncmp(line, target_line, length) == 0) {
            has_target = true;
            break;
        }
        if (!end) break;
        line = end + 1;
    }

    bool has_main = false;
    for (const char *cursor = source; (cursor = strstr(cursor, "main")) != NULL; cursor++) {
        const char *after = cursor + 4;
        while (*after == ' ' || *after == '\t' || *after == '\r' || *after == '\n') after++;
        if (*after == '(') {
            has_main = true;
            break;
        }
    }
    free(makefile);
    free(source);
    return has_target && has_main;
}

static void metadata_requirements(const char *metadata, name_list *required) {
    if (metadata) json_string_array(metadata, "required_hardwares", required);
}

static void metadata_modules(const char *metadata, name_list *required) {
    if (metadata) json_string_array(metadata, "required_modules", required);
}

static void metadata_optional(const char *metadata, name_list *optional) {
    if (metadata) applicable_names(metadata, optional);
}

static bool validate_module_applicability(const name_list *modules,
    const name_list *required_hardware, const name_list *optional_hardware) {
    for (size_t i = 0; i < modules->count; i++) {
        char *metadata = read_metadata(repository_root, "modules", modules->names[i]);
        if (!metadata) {
            snprintf(manager_error, sizeof(manager_error),
                "Missing module metadata: %s", modules->names[i]);
            return false;
        }
        name_list module_hardware = {0};
        metadata_requirements(metadata, &module_hardware);
        bool applicable = true;
        for (size_t j = 0; j < module_hardware.count; j++) {
            if (!list_has(required_hardware, module_hardware.names[j]) &&
                !list_has(optional_hardware, module_hardware.names[j])) {
                applicable = false;
                break;
            }
        }
        list_free(&module_hardware);
        free(metadata);
        if (!applicable) {
            snprintf(manager_error, sizeof(manager_error),
                "Module '%s' requires hardware that this template does not support",
                modules->names[i]);
            return false;
        }
    }
    return true;
}

static bool csv_to_list(const char *csv, name_list *list) {
    if (!csv || !*csv) return true;
    char *copy = strdup(csv);
    if (!copy) {
        fail("Out of memory");
        return false;
    }
    char *save = NULL;
    for (char *item = strtok_r(copy, ",", &save); item; item = strtok_r(NULL, ",", &save)) {
        trim(item);
        if (!safe_name(item)) {
            snprintf(manager_error, sizeof(manager_error), "Invalid selection '%s'", item);
            free(copy);
            return false;
        }
        list_add(list, item);
    }
    free(copy);
    return true;
}

static bool module_metadata_and_sources(const name_list *modules,
    name_list *required_hardware, name_list *required_modules, name_list *optional_hardware) {
    for (size_t i = 0; i < modules->count; i++) {
        char *metadata = read_metadata(repository_root, "modules", modules->names[i]);
        if (!metadata) {
            snprintf(manager_error, sizeof(manager_error), "Missing module metadata: %s",
                modules->names[i]);
            return false;
        }
        metadata_requirements(metadata, required_hardware);
        metadata_modules(metadata, required_modules);
        metadata_optional(metadata, optional_hardware);
        free(metadata);
        char *source = module_source(modules->names[i]);
        free(source);
        if (!source) return false;
    }
    return true;
}

static bool expand_required_modules(name_list *modules, name_list *required_modules) {
    for (size_t i = 0; i < required_modules->count; i++) {
        if (!module_exists(required_modules->names[i])) {
            snprintf(manager_error, sizeof(manager_error),
                "Template requires unknown module '%s'", required_modules->names[i]);
            return false;
        }
        list_add(modules, required_modules->names[i]);
    }
    return true;
}

static bool append_makefile(const char *project_path, const char *template_name) {
    char path[PATH_MAX];
    append_path(path, sizeof(path), project_path, "Makefile");
    FILE *file = fopen(path, "wb");
    if (!file) {
        snprintf(manager_error, sizeof(manager_error), "Cannot create project Makefile: %s",
            strerror(errno));
        return false;
    }
    fprintf(file, ".PHONY: all clean\n\nall:\n"
        "\t$(MAKE) -C main_program/%s\n\nclean:\n"
        "\t$(MAKE) -C main_program/%s clean\n", template_name, template_name);
    bool ok = fclose(file) == 0;
    if (!ok) fail("Failed closing generated Makefile");
    return ok;
}

static bool append_module_project_makefile(const char *project_path, const char *module_name) {
    char path[PATH_MAX];
    if (!append_path(path, sizeof(path), project_path, "Makefile")) return false;
    FILE *file = fopen(path, "wb");
    if (!file) {
        snprintf(manager_error, sizeof(manager_error), "Cannot create project Makefile: %s",
            strerror(errno));
        return false;
    }
    fprintf(file, "FIRMWARE_MODULE := %s\n\n.PHONY: all clean\n\nall:\n"
        "\trm -f modules/%s/%s.bin modules/%s/%s.elf modules/%s/%s.hex "
        "modules/%s/%s.lst modules/%s/%s.map drivers/Hardware/generated_ch32v003.ld\n"
        "\t$(MAKE) -C modules/%s\n\nclean:\n"
        "\trm -f modules/%s/%s.bin modules/%s/%s.elf modules/%s/%s.hex "
        "modules/%s/%s.lst modules/%s/%s.map drivers/Hardware/generated_ch32v003.ld\n",
        module_name,
        module_name, module_name, module_name, module_name, module_name,
        module_name, module_name, module_name, module_name, module_name,
        module_name,
        module_name, module_name, module_name, module_name, module_name,
        module_name, module_name, module_name, module_name, module_name);
    bool ok = fclose(file) == 0;
    if (!ok) fail("Failed closing generated Makefile");
    return ok;
}

static bool append_project_readme(const char *project_path, const char *template_name,
    const name_list *modules, const name_list *hardware) {
    char path[PATH_MAX];
    append_path(path, sizeof(path), project_path, "README.md");
    FILE *file = fopen(path, "wb");
    if (!file) {
        snprintf(manager_error, sizeof(manager_error), "Cannot create project README: %s",
            strerror(errno));
        return false;
    }
    fprintf(file, "# Generated Firmware Project\n\n");
    if (strcmp(template_name, "none") == 0) {
        fprintf(file, "Template: none (the selected module is the firmware project)\n\n");
    } else {
        fprintf(file, "Template: `%s`\n\n", template_name);
        fprintf(file, "The rendered template is in `main_program/%s/`; selected module "
            "sources are copied into `modules/` and compiled as part of its firmware.\n\n",
            template_name);
    }
    fprintf(file, "Modules:\n");
    for (size_t i = 0; i < modules->count; i++) fprintf(file, "- `%s`\n", modules->names[i]);
    fprintf(file, "\nIncluded hardware drivers:\n");
    for (size_t i = 0; i < hardware->count; i++) fprintf(file, "- `%s`\n", hardware->names[i]);
    fprintf(file, "\nBuild with `make`; clean with `make clean`.\n");
    bool ok = fclose(file) == 0;
    if (!ok) fail("Failed closing generated README");
    return ok;
}

static void append_json_string(string_buffer *buffer, const char *text) {
        buffer_append(buffer, "\"");
        for (const unsigned char *cursor = (const unsigned char *)text; *cursor; cursor++) {
            char escaped[8];
            switch (*cursor) {
            case '"': buffer_append(buffer, "\\\""); break;
            case '\\': buffer_append(buffer, "\\\\"); break;
            case '\n': buffer_append(buffer, "\\n"); break;
            case '\r': buffer_append(buffer, "\\r"); break;
            case '\t': buffer_append(buffer, "\\t"); break;
            default:
                if (*cursor < 0x20) {
                    snprintf(escaped, sizeof(escaped), "\\u%04x", *cursor);
                    buffer_append(buffer, escaped);
                } else {
                    buffer_append_n(buffer, (const char *)cursor, 1);
                }
            }
        }
        buffer_append(buffer, "\"");
    }

static void append_json_list(string_buffer *buffer, const name_list *list) {
        buffer_append(buffer, "[");
        for (size_t i = 0; i < list->count; i++) {
            if (i) buffer_append(buffer, ",");
            append_json_string(buffer, list->names[i]);
        }
        buffer_append(buffer, "]");
    }

static bool append_catalog_group(string_buffer *buffer, const char *kind,
    const char *group_name) {
        char directory_path[PATH_MAX];
        if (!append_path(directory_path, sizeof(directory_path), repository_root, kind)) return false;
        name_list items = {0};
        if (!directory_names(directory_path, &items, true)) return false;
        buffer_append(buffer, "\"");
        buffer_append(buffer, group_name);
        buffer_append(buffer, "\":[");
        bool first = true;
        for (size_t i = 0; i < items.count; i++) {
            if (strcmp(group_name, "modules") == 0 &&
                strcmp(items.names[i], "template_module") == 0) continue;
            char *metadata = read_metadata(repository_root, kind, items.names[i]);
            if (!metadata) continue;
            char *display_name = json_string_value(metadata, "name");
            char *description = json_string_value(metadata, "description");
            char *type = json_string_value(metadata, "type");
            char *author = json_string_value(metadata, "author");
            name_list required = {0}, optional = {0}, required_modules = {0};
            metadata_requirements(metadata, &required);
            metadata_optional(metadata, &optional);
            metadata_modules(metadata, &required_modules);
            if (!first) buffer_append(buffer, ",");
            first = false;
            buffer_append(buffer, "{\"id\":");
            append_json_string(buffer, items.names[i]);
            buffer_append(buffer, ",\"name\":");
            append_json_string(buffer, display_name ? display_name : items.names[i]);
            buffer_append(buffer, ",\"description\":");
            append_json_string(buffer, description ? description : "");
            buffer_append(buffer, ",\"author\":");
            append_json_string(buffer, author ? author : "");
            buffer_append(buffer, ",\"type\":");
            append_json_string(buffer, type ? type : "");
            buffer_append(buffer, ",\"required_hardwares\":");
            append_json_list(buffer, &required);
            buffer_append(buffer, ",\"applicable_hardwares\":");
            append_json_list(buffer, &optional);
            buffer_append(buffer, ",\"required_modules\":");
            append_json_list(buffer, &required_modules);
            if (strcmp(group_name, "modules") == 0) {
                buffer_append(buffer, ",\"firmware_project\":");
                buffer_append(buffer, module_can_be_firmware_project(items.names[i]) ? "true" : "false");
            }
            buffer_append(buffer, "}");
            free(metadata);
            free(display_name);
            free(description);
            free(author);
            free(type);
            list_free(&required);
            list_free(&optional);
            list_free(&required_modules);
        }
        buffer_append(buffer, "]");
        list_free(&items);
        return manager_error[0] == '\0';
    }

static char *build_catalog(void) {
        manager_error[0] = '\0';
        string_buffer output;
        buffer_init(&output);
        buffer_append(&output, "{\"api_version\":2,");
        append_catalog_group(&output, "template", "templates");
        buffer_append(&output, ",");
        append_catalog_group(&output, "modules", "modules");
        buffer_append(&output, "}");
        if (manager_error[0]) {
            free(output.data);
            return NULL;
        }
        return buffer_take(&output);
    }

static int hex_value(char character) {
        if (character >= '0' && character <= '9') return character - '0';
        if (character >= 'a' && character <= 'f') return character - 'a' + 10;
        if (character >= 'A' && character <= 'F') return character - 'A' + 10;
        return -1;
    }

static char *url_decode(const char *value) {
        string_buffer output;
        buffer_init(&output);
        for (const char *cursor = value; *cursor; cursor++) {
            if (*cursor == '+') {
                buffer_append(&output, " ");
            } else if (*cursor == '%' && cursor[1] && cursor[2]) {
                int high = hex_value(cursor[1]);
                int low = hex_value(cursor[2]);
                if (high < 0 || low < 0) {
                    free(output.data);
                    fail("Invalid URL encoding");
                    return NULL;
                }
                char decoded = (char)((high << 4) | low);
                if (decoded == '\0') {
                    free(output.data);
                    fail("Invalid NUL in form data");
                    return NULL;
                }
                buffer_append_n(&output, &decoded, 1);
                cursor += 2;
            } else {
                buffer_append_n(&output, cursor, 1);
            }
        }
        return buffer_take(&output);
    }

static char *form_value(const char *body, const char *key) {
        size_t key_length = strlen(key);
        const char *cursor = body;
        while (*cursor) {
            const char *end = strchr(cursor, '&');
            size_t pair_length = end ? (size_t)(end - cursor) : strlen(cursor);
            const char *equals = memchr(cursor, '=', pair_length);
            if (equals && (size_t)(equals - cursor) == key_length &&
                strncmp(cursor, key, key_length) == 0) {
                size_t value_length = pair_length - key_length - 1;
                char *encoded = malloc(value_length + 1);
                if (!encoded) {
                    fail("Out of memory");
                    return NULL;
                }
                memcpy(encoded, equals + 1, value_length);
                encoded[value_length] = '\0';
                char *decoded = url_decode(encoded);
                free(encoded);
                return decoded;
            }
            if (!end) break;
            cursor = end + 1;
        }
        return strdup("");
    }

static void respond(int client, int status, const char *content_type, const char *body) {
        const char *reason = status == 200 ? "OK" : status == 400 ? "Bad Request" :
            status == 404 ? "Not Found" : "Internal Server Error";
        char header[512];
        size_t body_length = strlen(body);
        int header_length = snprintf(header, sizeof(header),
            "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\n"
            "Connection: close\r\nAccess-Control-Allow-Origin: http://127.0.0.1:%d\r\n"
            "Cache-Control: no-store\r\n\r\n",
            status, reason, content_type, body_length, SERVER_PORT);
        (void)send(client, header, (size_t)header_length, 0);
        (void)send(client, body, body_length, 0);
    }

static bool read_http_request(int client, char *request, size_t capacity,
    size_t *header_length, size_t *request_length) {
        *request_length = 0;
        while (*request_length + 1 < capacity) {
            ssize_t got = recv(client, request + *request_length,
                capacity - *request_length - 1, 0);
            if (got <= 0) return false;
            *request_length += (size_t)got;
            request[*request_length] = '\0';
            char *separator = strstr(request, "\r\n\r\n");
            if (separator) {
                *header_length = (size_t)(separator + 4 - request);
                return true;
            }
        }
        return false;
    }

static size_t request_content_length(const char *headers) {
        const char *line = strstr(headers, "\r\n");
        while (line && line[2] && line[2] != '\r') {
            line += 2;
            if (strncasecmp(line, "Content-Length:", 15) == 0) {
                return (size_t)strtoul(line + 15, NULL, 10);
            }
            line = strstr(line, "\r\n");
        }
        return 0;
    }

static void handle_client(int client) {
        char *request = malloc(MAX_REQUEST + 1);
        if (!request) {
            respond(client, 500, "text/plain", "Out of memory");
            return;
        }
        size_t header_length = 0, request_length = 0;
        if (!read_http_request(client, request, MAX_REQUEST, &header_length, &request_length)) {
            free(request);
            respond(client, 400, "text/plain", "Invalid request");
            return;
        }
        size_t content_length = request_content_length(request);
        if (content_length > MAX_REQUEST - header_length) {
            free(request);
            respond(client, 400, "text/plain", "Request body is too large");
            return;
        }
        while (request_length < header_length + content_length) {
            ssize_t got = recv(client, request + request_length,
                MAX_REQUEST - request_length, 0);
            if (got <= 0) {
                free(request);
                respond(client, 400, "text/plain", "Incomplete request body");
                return;
            }
            request_length += (size_t)got;
        }
        request[header_length + content_length] = '\0';

        char method[16] = {0}, path[256] = {0};
        sscanf(request, "%15s %255s", method, path);
        if (strcmp(method, "GET") == 0 && strcmp(path, "/") == 0) {
            char index_path[PATH_MAX];
            char manager_directory[PATH_MAX];
            if (!append_path(manager_directory, sizeof(manager_directory), repository_root,
                    "Manager_tool") ||
                !append_path(index_path, sizeof(index_path), manager_directory, "index.html")) {
                respond(client, 500, "text/plain", manager_error);
                free(request);
                return;
            }
            size_t length = 0;
            char *html = read_file(index_path, &length);
            if (html) {
                respond(client, 200, "text/html; charset=utf-8", html);
                free(html);
            } else {
                respond(client, 500, "text/plain", "Cannot read Manager_tool/index.html");
            }
        } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/catalog") == 0) {
            char *catalog = build_catalog();
            if (catalog) {
                respond(client, 200, "application/json; charset=utf-8", catalog);
                free(catalog);
            } else {
                respond(client, 500, "text/plain; charset=utf-8", manager_error);
            }
        } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/generate") == 0) {
            const char *body = request + header_length;
            char *project = form_value(body, "project");
            char *template_name = form_value(body, "template");
            char *modules = form_value(body, "modules");
            char *hardware = form_value(body, "hardware");
            char *overwrite_value = form_value(body, "overwrite");
            char generated_path[PATH_MAX];
            if (project && template_name && modules && hardware &&
                generate_project(project, template_name, modules, hardware,
                    overwrite_value && strcmp(overwrite_value, "true") == 0,
                    generated_path, sizeof(generated_path))) {
                string_buffer response;
                buffer_init(&response);
                buffer_append(&response, "{\"ok\":true,\"path\":");
                append_json_string(&response, generated_path);
                buffer_append(&response, "}");
                respond(client, 200, "application/json; charset=utf-8", response.data);
                free(response.data);
            } else {
                const char *error = manager_error[0] ? manager_error : "Invalid form submission";
                string_buffer response;
                buffer_init(&response);
                buffer_append(&response, "{\"ok\":false,\"error\":");
                append_json_string(&response, error);
                buffer_append(&response, "}");
                respond(client, 400, "application/json; charset=utf-8", response.data);
                free(response.data);
            }
            free(project);
            free(template_name);
            free(modules);
            free(hardware);
            free(overwrite_value);
        } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/build") == 0) {
            const char *body = request + header_length;
            char *project = form_value(body, "project");
            char artifact_path[PATH_MAX];
            char build_output[PROJECT_BUILD_OUTPUT_SIZE] = {0};
            char build_error[8192];
            if (project && build_generated_project(repository_root, project,
                    artifact_path, sizeof(artifact_path), build_output,
                    sizeof(build_output), build_error, sizeof(build_error))) {
                string_buffer response;
                buffer_init(&response);
                buffer_append(&response, "{\"ok\":true,\"path\":");
                append_json_string(&response, artifact_path);
                buffer_append(&response, ",\"build_output\":");
                append_json_string(&response, build_output);
                buffer_append(&response, "}");
                respond(client, 200, "application/json; charset=utf-8", response.data);
                free(response.data);
            } else {
                string_buffer response;
                buffer_init(&response);
                buffer_append(&response, "{\"ok\":false,\"error\":");
                append_json_string(&response, project
                    ? build_error : "Missing generated project name");
                buffer_append(&response, ",\"build_output\":");
                append_json_string(&response, build_output);
                buffer_append(&response, "}");
                respond(client, 400, "application/json; charset=utf-8", response.data);
                free(response.data);
            }
            free(project);
        } else {
            respond(client, 404, "text/plain", "Not found");
        }
        free(request);
    }

static bool locate_repository(const char *argument) {
        if (argument) {
            if (strlen(argument) >= sizeof(repository_root)) return false;
            snprintf(repository_root, sizeof(repository_root), "%s", argument);
        } else if (!getcwd(repository_root, sizeof(repository_root))) {
            return false;
        }
        if (is_directory(repository_root)) {
            char check[PATH_MAX], parent[PATH_MAX];
            if (append_path(check, sizeof(check), repository_root, "modules") &&
                is_directory(check)) return true;
            if (append_path(parent, sizeof(parent), repository_root, "..") &&
                append_path(check, sizeof(check), parent, "modules") && is_directory(check)) {
                strcpy(repository_root, parent);
                return true;
            }
        }
        fail("Run the manager from the repository root or pass --root <path>");
        return false;
    }

int main(int argc, char **argv) {
        const char *root_argument = NULL;
        int port = SERVER_PORT;
        for (int i = 1; i < argc; i++) {
            if (strcmp(argv[i], "--root") == 0 && i + 1 < argc) root_argument = argv[++i];
            else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) port = atoi(argv[++i]);
            else {
                fprintf(stderr, "Usage: %s [--root repository] [--port number]\n", argv[0]);
                return 2;
            }
        }
        if (port < 1024 || port > 65535 || !locate_repository(root_argument)) {
            fprintf(stderr, "%s\n", manager_error[0] ? manager_error : "Invalid port");
            return 2;
        }
        signal(SIGPIPE, SIG_IGN);
        int server = socket(AF_INET, SOCK_STREAM, 0);
        if (server < 0) {
            perror("socket");
            return 1;
        }
        int reuse = 1;
        setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
        struct sockaddr_in address = {
            .sin_family = AF_INET,
            .sin_addr.s_addr = htonl(INADDR_LOOPBACK),
            .sin_port = htons((uint16_t)port)
        };
        if (bind(server, (struct sockaddr *)&address, sizeof(address)) != 0 ||
            listen(server, 8) != 0) {
            perror("bind/listen");
            close(server);
            return 1;
        }
        printf("Manager_tool: http://127.0.0.1:%d/ (Ctrl+C to stop)\n", port);
        fflush(stdout);
        for (;;) {
            int client = accept(server, NULL, NULL);
            if (client < 0) {
                if (errno == EINTR) continue;
                perror("accept");
                continue;
            }
            struct timeval receive_timeout = {.tv_sec = 5, .tv_usec = 0};
            if (setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &receive_timeout,
                    sizeof(receive_timeout)) != 0) {
                perror("setsockopt(SO_RCVTIMEO)");
                close(client);
                continue;
            }
            handle_client(client);
            close(client);
        }
    }
static bool generate_project(const char *project_name, const char *template_name,
    const char *module_csv, const char *hardware_csv, bool overwrite,
    char *output_path, size_t output_size) {
    manager_error[0] = '\0';
    char project_path[PATH_MAX] = {0};
    char destination_path[PATH_MAX] = {0};
    char backup_path[PATH_MAX] = {0};
    bool project_created = false;
    bool destination_backed_up = false;
    bool no_template = strcmp(template_name, "none") == 0;
    if (!safe_name(project_name) || !safe_name(template_name)) {
        fail("Project and template names may contain only letters, numbers, underscores, and hyphens");
        return false;
    }
    name_list modules = {0}, hardware = {0}, optional_allowed = {0};
    name_list required_modules = {0};
    if (!csv_to_list(module_csv, &modules) || !csv_to_list(hardware_csv, &active_applied_hardware)) {
        goto failed;
    }
    if (no_template && modules.count != 1) {
        fail("No template projects require exactly one selected module");
        goto failed;
    }
    if (no_template && !module_can_be_firmware_project(modules.names[0])) {
        snprintf(manager_error, sizeof(manager_error),
            "Module '%s' cannot be used as a firmware project; it must define its own firmware target and main function",
            modules.names[0]);
        goto failed;
    }

    char *template_metadata = no_template ? NULL : read_metadata(repository_root, "template", template_name);
    if (!no_template && !template_metadata) {
        snprintf(manager_error, sizeof(manager_error), "Unknown template '%s'", template_name);
        goto failed;
    }
    if (!no_template) {
        metadata_requirements(template_metadata, &hardware);
        metadata_modules(template_metadata, &required_modules);
        metadata_optional(template_metadata, &optional_allowed);
        if (!expand_required_modules(&modules, &required_modules)) {
            free(template_metadata);
            goto failed;
        }
    }
    if (!no_template && !validate_module_applicability(&modules, &hardware, &optional_allowed)) {
        free(template_metadata);
        goto failed;
    }
    for (size_t previous_count = SIZE_MAX; previous_count != modules.count;) {
        previous_count = modules.count;
        if (!module_metadata_and_sources(&modules, &hardware, &required_modules, &optional_allowed) ||
            !expand_required_modules(&modules, &required_modules)) {
            free(template_metadata);
            goto failed;
        }
        if (!no_template && !validate_module_applicability(&modules, &hardware, &optional_allowed)) {
            free(template_metadata);
            goto failed;
        }
    }
    for (size_t i = 0; i < active_applied_hardware.count; i++) {
        if (!list_has(&optional_allowed, active_applied_hardware.names[i])) {
            snprintf(manager_error, sizeof(manager_error),
                "Optional hardware '%s' is not declared by this template or its modules",
                active_applied_hardware.names[i]);
            free(template_metadata);
            goto failed;
        }
    }

    char firmware_path[PATH_MAX], projects_path[PATH_MAX];
    if (!append_path(firmware_path, sizeof(firmware_path), repository_root, "firmware") ||
        !append_path(projects_path, sizeof(projects_path), firmware_path, "project_codes") ||
        !append_path(destination_path, sizeof(destination_path), projects_path, project_name) ||
        !make_directories(projects_path)) {
        free(template_metadata);
        goto failed;
    }
    struct stat destination_status;
    bool destination_exists = lstat(destination_path, &destination_status) == 0;
    if (!destination_exists && errno != ENOENT) {
        snprintf(manager_error, sizeof(manager_error), "Cannot inspect project destination: %s",
            strerror(errno));
        free(template_metadata);
        goto failed;
    }
    if (destination_exists && !overwrite) {
        snprintf(manager_error, sizeof(manager_error),
            "Project already exists. Enable 'Replace existing project' to overwrite it.");
        free(template_metadata);
        goto failed;
    }
    if (destination_exists && !S_ISDIR(destination_status.st_mode)) {
        snprintf(manager_error, sizeof(manager_error),
            "Existing project path is not a directory; refusing to replace it");
        free(template_metadata);
        goto failed;
    }
    int temp_written = snprintf(project_path, sizeof(project_path),
        "%s/.%s.tmp.%ld", projects_path, project_name, (long)getpid());
    int backup_written = snprintf(backup_path, sizeof(backup_path),
        "%s/.%s.backup.%ld", projects_path, project_name, (long)getpid());
    if (temp_written < 0 || (size_t)temp_written >= sizeof(project_path) ||
        backup_written < 0 || (size_t)backup_written >= sizeof(backup_path)) {
        fail("Temporary project path is too long");
        free(template_metadata);
        goto failed;
    }
    if (lstat(project_path, &destination_status) == 0) {
        fail("A temporary project path already exists; remove it before retrying");
        free(template_metadata);
        goto failed;
    }
    if (errno != ENOENT) {
        snprintf(manager_error, sizeof(manager_error), "Cannot inspect temporary project path: %s",
            strerror(errno));
        free(template_metadata);
        goto failed;
    }
    if (lstat(backup_path, &destination_status) == 0) {
        fail("A temporary project backup already exists; remove it before retrying");
        free(template_metadata);
        goto failed;
    }
    if (errno != ENOENT) {
        snprintf(manager_error, sizeof(manager_error), "Cannot inspect temporary backup path: %s",
            strerror(errno));
        free(template_metadata);
        goto failed;
    }
    if (mkdir(project_path, 0755) != 0) {
        snprintf(manager_error, sizeof(manager_error), "Cannot create temporary project directory: %s",
            strerror(errno));
        free(template_metadata);
        goto failed;
    }
    project_created = true;

    active_modules = modules;
    active_required_hardware = hardware;
    render_context context = {
        .template_name = "",
        .name = "",
        .modules = &active_modules,
        .required_hardware = &active_required_hardware,
        .applied_hardware = &active_applied_hardware
    };
    snprintf(context.template_name, sizeof(context.template_name), "%s", template_name);

    if (!no_template) {
        char template_source[PATH_MAX], template_destination[PATH_MAX];
        char source_template_root[PATH_MAX], destination_template_root[PATH_MAX];
        if (!append_path(source_template_root, sizeof(source_template_root), repository_root, "template") ||
            !append_path(template_source, sizeof(template_source), source_template_root, template_name) ||
            !append_path(destination_template_root, sizeof(destination_template_root), project_path, "main_program") ||
            !append_path(template_destination, sizeof(template_destination), destination_template_root, template_name)) {
            free(template_metadata);
            goto failed;
        }
        if (!copy_tree(template_source, template_destination, &context, true)) {
            free(template_metadata);
            goto failed;
        }
    }

    for (size_t i = 0; i < modules.count; i++) {
        char source[PATH_MAX], destination[PATH_MAX];
        char source_root[PATH_MAX], destination_root[PATH_MAX];
        if (!append_path(source_root, sizeof(source_root), repository_root, "modules") ||
            !append_path(source, sizeof(source), source_root, modules.names[i]) ||
            !append_path(destination_root, sizeof(destination_root), project_path, "modules") ||
            !append_path(destination, sizeof(destination), destination_root, modules.names[i])) {
            free(template_metadata);
            goto failed;
        }
        if (!copy_tree(source, destination, NULL, false)) {
            free(template_metadata);
            goto failed;
        }
        if (!no_template &&
            (strcmp(template_name, "inspire-matrix") == 0 ||
             strcmp(template_name, "inspire3d-risc-v") == 0) &&
            !write_module_entry_point(destination, modules.names[i], template_name)) {
            free(template_metadata);
            goto failed;
        }
    }

    name_list all_hardware = {0};
    list_add(&all_hardware, "Hardware");
    list_add(&all_hardware, "Emulators");
    for (size_t i = 0; i < hardware.count; i++) list_add(&all_hardware, hardware.names[i]);
    for (size_t i = 0; i < active_applied_hardware.count; i++) {
        list_add(&all_hardware, active_applied_hardware.names[i]);
    }
    for (size_t i = 0; i < all_hardware.count; i++) {
        char source[PATH_MAX], destination[PATH_MAX];
        char source_root[PATH_MAX], destination_root[PATH_MAX];
        if (!append_path(source_root, sizeof(source_root), repository_root, "drivers") ||
            !append_path(source, sizeof(source), source_root, all_hardware.names[i]) ||
            !append_path(destination_root, sizeof(destination_root), project_path, "drivers") ||
            !append_path(destination, sizeof(destination), destination_root, all_hardware.names[i])) {
            list_free(&all_hardware);
            free(template_metadata);
            goto failed;
        }
        if (!is_directory(source)) {
            snprintf(manager_error, sizeof(manager_error), "Required driver directory not found: %s",
                all_hardware.names[i]);
            list_free(&all_hardware);
            free(template_metadata);
            goto failed;
        }
        if (!copy_tree(source, destination, NULL, false)) {
            list_free(&all_hardware);
            free(template_metadata);
            goto failed;
        }
    }
    list_free(&all_hardware);

    const char *shared_directories[] = {"data", "Utils"};
    for (size_t i = 0; i < sizeof(shared_directories) / sizeof(shared_directories[0]); i++) {
        char source[PATH_MAX], destination[PATH_MAX];
        if (!append_path(source, sizeof(source), repository_root, shared_directories[i]) ||
            !append_path(destination, sizeof(destination), project_path, shared_directories[i])) {
            free(template_metadata);
            goto failed;
        }
        if (is_directory(source) && !copy_tree(source, destination, NULL, false)) {
            free(template_metadata);
            goto failed;
        }
    }
    if (!(no_template
            ? append_module_project_makefile(project_path, modules.names[0])
            : append_makefile(project_path, template_name)) ||
        !append_project_readme(project_path, template_name, &modules, &hardware)) {
        free(template_metadata);
        goto failed;
    }
    free(template_metadata);
    if (strlen(project_path) >= output_size) {
        fail("Generated project path is too long");
        goto failed;
    }
    if (destination_exists) {
        if (rename(destination_path, backup_path) != 0) {
            snprintf(manager_error, sizeof(manager_error), "Cannot back up existing project: %s",
                strerror(errno));
            goto failed;
        }
        destination_backed_up = true;
    }
    if (rename(project_path, destination_path) != 0) {
        int saved_errno = errno;
        if (destination_backed_up) {
            if (rename(backup_path, destination_path) != 0) {
                snprintf(manager_error, sizeof(manager_error),
                    "Cannot install replacement project (%s) or restore previous project (%s)",
                    strerror(saved_errno), strerror(errno));
                destination_backed_up = false;
            } else {
                destination_backed_up = false;
                snprintf(manager_error, sizeof(manager_error),
                    "Cannot install generated project: %s; previous project was restored",
                    strerror(saved_errno));
            }
        } else {
            snprintf(manager_error, sizeof(manager_error), "Cannot install generated project: %s",
                strerror(saved_errno));
        }
        goto failed;
    }
    project_created = false;
    if (destination_backed_up) {
        if (!remove_tree(backup_path)) {
            snprintf(manager_error, sizeof(manager_error),
                "Project was replaced, but the previous project backup could not be removed: %.700s",
                backup_path);
            goto failed;
        }
        destination_backed_up = false;
    }
    strcpy(output_path, destination_path);
    list_free(&modules);
    list_free(&hardware);
    list_free(&optional_allowed);
    list_free(&required_modules);
    list_free(&active_applied_hardware);
    active_modules = (name_list){0};
    active_required_hardware = (name_list){0};
    return true;

failed:
    if (project_created && !remove_tree(project_path)) {
        char original_error[sizeof(manager_error)];
        snprintf(original_error, sizeof(original_error), "%.400s", manager_error);
        snprintf(manager_error, sizeof(manager_error),
            "%.400s; failed to remove partial project at %.500s", original_error, project_path);
    }
    if (destination_backed_up) {
        snprintf(manager_error, sizeof(manager_error),
            "%.400s; previous project backup remains at %.500s",
            manager_error[0] ? manager_error : "Project generation failed", backup_path);
    }
    list_free(&modules);
    list_free(&hardware);
    list_free(&optional_allowed);
    list_free(&required_modules);
    list_free(&active_applied_hardware);
    active_modules = (name_list){0};
    active_required_hardware = (name_list){0};
    return false;
}
