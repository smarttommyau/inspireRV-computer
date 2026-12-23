#define _POSIX_C_SOURCE 200809L

#include "manager_internal.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static bool evaluate_index(const char *expression, const render_context *context, size_t *index) {
    char *end = NULL;
    unsigned long number = strtoul(expression, &end, 10);
    if (end != expression && *end == '\0') {
        *index = (size_t)number;
        return true;
    }
    if (strcmp(expression, context->loop_name) == 0 && context->loop_name[0]) {
        *index = context->loop_index;
        return true;
    }
    snprintf(manager_error, sizeof(manager_error), "Unknown template index variable '%s'", expression);
    return false;
}

static char *render_segment(const char *input, const render_context *context, size_t depth);
static char *render_segment_n(const char *input, size_t length,
    const render_context *context, size_t depth);

static char *extract_function(const char *source, const char *name) {
    char pattern[192];
    snprintf(pattern, sizeof(pattern), "%s(", name);
    const char *cursor = source;
    while ((cursor = strstr(cursor, pattern)) != NULL) {
        const char *line_start = cursor;
        while (line_start > source && line_start[-1] != '\n' && line_start[-1] != ';' &&
            line_start[-1] != '}' && line_start[-1] != '{') line_start--;
        const char *open = strchr(cursor + strlen(pattern), '{');
        const char *semicolon = strchr(cursor + strlen(pattern), ';');
        if (!open || (semicolon && semicolon < open)) {
            cursor += strlen(pattern);
            continue;
        }
        int depth = 0;
        bool quoted = false;
        char quote = '\0';
        bool escaped = false;
        const char *end = open;
        for (; *end; end++) {
            if (quoted) {
                if (escaped) escaped = false;
                else if (*end == '\\') escaped = true;
                else if (*end == quote) quoted = false;
                continue;
            }
            if (*end == '"' || *end == '\'') {
                quoted = true;
                quote = *end;
            } else if (*end == '{') depth++;
            else if (*end == '}' && --depth == 0) {
                end++;
                size_t length = (size_t)(end - line_start);
                char *function = malloc(length + 1);
                if (!function) {
                    fail("Out of memory");
                    return NULL;
                }
                memcpy(function, line_start, length);
                function[length] = '\0';
                return function;
            }
        }
        cursor += strlen(pattern);
    }
    snprintf(manager_error, sizeof(manager_error),
        "Function '%s' was not found in selected module", name);
    return NULL;
}

static const char *find_block_end(const char *open) {
    int braces = 1;
    bool quoted = false;
    char quote = '\0';
    bool escaped = false;
    bool line_comment = false;
    bool block_comment = false;
    for (const char *cursor = open + 1; *cursor; cursor++) {
        if (line_comment) {
            if (*cursor == '\n') line_comment = false;
            continue;
        }
        if (block_comment) {
            if (cursor[0] == '*' && cursor[1] == '/') {
                block_comment = false;
                cursor++;
            }
            continue;
        }
        if (quoted) {
            if (escaped) escaped = false;
            else if (*cursor == '\\') escaped = true;
            else if (*cursor == quote) quoted = false;
            continue;
        }
        if (cursor[0] == '/' && cursor[1] == '/') {
            line_comment = true;
            cursor++;
        } else if (cursor[0] == '/' && cursor[1] == '*') {
            block_comment = true;
            cursor++;
        } else if (*cursor == '"' || *cursor == '\'') {
            quoted = true;
            quote = *cursor;
        } else if (*cursor == '{') {
            braces++;
        } else if (*cursor == '}' && --braces == 0) {
            return cursor;
        }
    }
    return NULL;
}

bool module_exists(const char *name) {
    char path[PATH_MAX];
    char modules[PATH_MAX], module[PATH_MAX];
    return safe_name(name) &&
        append_path(modules, sizeof(modules), repository_root, "modules") &&
        append_path(module, sizeof(module), modules, name) &&
        append_path(path, sizeof(path), module, "metadata.json") &&
        access(path, R_OK) == 0;
}

static char *render_module_code(const char *module_name, const char *member) {
    if (!module_exists(module_name)) {
        snprintf(manager_error, sizeof(manager_error), "Unknown module '%s'", module_name);
        return NULL;
    }
    if (strcmp(member, "headers") == 0) {
        char directory[PATH_MAX];
        char modules[PATH_MAX];
        if (!append_path(modules, sizeof(modules), repository_root, "modules") ||
            !append_path(directory, sizeof(directory), modules, module_name)) return NULL;
        DIR *dir = opendir(directory);
        if (!dir) return strdup("");
        string_buffer output;
        buffer_init(&output);
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            size_t length = strlen(entry->d_name);
            if (length > 2 && strcmp(entry->d_name + length - 2, ".h") == 0) {
                if (strcmp(entry->d_name, "funconfig.h") == 0) continue;
                char include[PATH_MAX];
                snprintf(include, sizeof(include),
                    "#include \"../../modules/%s/%s\"\n",
                    module_name, entry->d_name);
                buffer_append(&output, include);
            }
        }
        closedir(dir);
        return buffer_take(&output);
    }
    char *source = module_source(module_name);
    if (!source) return NULL;
    char *function = extract_function(source, strcmp(member, "main") == 0 ? "main" : member);
    free(source);
    if (!function) return NULL;

    if (strcmp(member, "main") == 0) {
        string_buffer sb;
        buffer_init(&sb);
        const char *cursor = function;
        const char *pos;
        while ((pos = strstr(cursor, "main")) != NULL) {
            buffer_append_n(&sb, cursor, (size_t)(pos - cursor));
            buffer_append(&sb, module_name);
            buffer_append(&sb, "_main");
            cursor = pos + 4;
        }
        buffer_append(&sb, cursor);
        free(function);
        function = buffer_take(&sb);
    }
    return function;
}

static char *render_variable(const char *expression, const render_context *context) {
    char value[64];
    if (strcmp(expression, "module_name") == 0) {
        return strdup(context->name);
    }
    if (strcmp(expression, "template_name") == 0) {
        return strdup(context->template_name);
    }
    if (strcmp(expression, "module_count") == 0 ||
        strcmp(expression, "module_length") == 0 ||
        strcmp(expression, "modules_length") == 0 ||
        strcmp(expression, "lengthof_modules") == 0) {
        snprintf(value, sizeof(value), "%zu", context->modules ? context->modules->count : 0);
        return strdup(value);
    }
    if (strcmp(expression, "applied_hardware_count") == 0 ||
        strcmp(expression, "applied_hardware_length") == 0 ||
        strcmp(expression, "hardware_applied_length") == 0 ||
        strcmp(expression, "lengthof_applied_modules") == 0 ||
        strcmp(expression, "optional_applied_hardware_count") == 0 ||
        strcmp(expression, "lengthof_optional_applied_modules") == 0 ||
        strcmp(expression, "optional_applied_hardware_length") == 0) {
        snprintf(value, sizeof(value), "%zu", context->applied_hardware
            ? context->applied_hardware->count : 0);
        return strdup(value);
    }
    if (strcmp(expression, "required_hardware_count") == 0 ||
        strcmp(expression, "required_hardware_length") == 0) {
        snprintf(value, sizeof(value), "%zu", context->required_hardware
            ? context->required_hardware->count : 0);
        return strdup(value);
    }
    if (strcmp(expression, context->loop_name) == 0 && context->loop_name[0]) {
        snprintf(value, sizeof(value), "%zu", context->loop_index);
        return strdup(value);
    }
    snprintf(manager_error, sizeof(manager_error), "Unknown template variable '%s'", expression);
    return NULL;
}

void trim(char *text) {
    size_t length = strlen(text);
    while (length && isspace((unsigned char)text[length - 1])) text[--length] = '\0';
    size_t start = 0;
    while (text[start] && isspace((unsigned char)text[start])) start++;
    if (start) memmove(text, text + start, strlen(text + start) + 1);
}

static bool parse_loop_header(const char *header, const char *prefix,
    char *variable, size_t variable_size) {
    size_t prefix_length = strlen(prefix);
    size_t length = strlen(header);
    if (length < prefix_length + 1 || strncmp(header, prefix, prefix_length) != 0 ||
        header[length - 1] != ')') return false;
    size_t variable_length = length - prefix_length - 1;
    if (variable_length >= variable_size) return false;
    memcpy(variable, header + prefix_length, variable_length);
    variable[variable_length] = '\0';
    trim(variable);
    return safe_name(variable);
}

static char *render_segment(const char *input, const render_context *context, size_t depth) {
    if (depth > 32) {
        fail("Template expansion exceeded maximum recursion depth");
        return NULL;
    }
    string_buffer output;
    buffer_init(&output);
    const char *cursor = input;
    while (*cursor && !manager_error[0]) {
        const char *tag_start = strstr(cursor, "{{");
        if (!tag_start) {
            buffer_append(&output, cursor);
            break;
        }
        buffer_append_n(&output, cursor, (size_t)(tag_start - cursor));
        const char *header_start = tag_start + 2;
        const char *open_brace = strchr(header_start, '{');
        const char *simple_end = strstr(header_start, "}}");
        bool is_block = open_brace && (!simple_end || open_brace < simple_end);
        char header[512];
        const char *body_start = NULL;
        const char *body_end = NULL;
        const char *tag_end = NULL;
        if (is_block) {
            size_t header_length = (size_t)(open_brace - header_start);
            if (header_length >= sizeof(header)) {
                fail("Template directive is too long");
                break;
            }
            memcpy(header, header_start, header_length);
            header[header_length] = '\0';
            trim(header);
            body_start = open_brace;
            body_end = find_block_end(body_start);
            if (!body_end) {
                snprintf(manager_error, sizeof(manager_error),
                    "Unclosed template block: %s", header);
                break;
            }
            tag_end = body_end + 1;
            while (isspace((unsigned char)*tag_end)) tag_end++;
            if (tag_end[0] != '}' || tag_end[1] != '}') {
                snprintf(manager_error, sizeof(manager_error),
                    "Expected '}}' after template block: %s", header);
                break;
            }
            tag_end += 2;
        } else {
            if (!simple_end) {
                fail("Unclosed template placeholder");
                break;
            }
            size_t header_length = (size_t)(simple_end - header_start);
            if (header_length >= sizeof(header)) {
                fail("Template directive is too long");
                break;
            }
            memcpy(header, header_start, header_length);
            header[header_length] = '\0';
            trim(header);
            tag_end = simple_end + 2;
        }

        char *replacement = NULL;
        if (is_block) {
            char variable[MAX_NAME];
            const char *body = body_start + 1;
            size_t body_length = (size_t)(body_end - body);
            if (parse_loop_header(header, "module_for(", variable, sizeof(variable))) {
                string_buffer combined;
                buffer_init(&combined);
                const name_list *list = context->modules;
                for (size_t i = 0; list && i < list->count; i++) {
                    render_context nested = *context;
                    snprintf(nested.loop_name, sizeof(nested.loop_name), "%s", variable);
                    nested.loop_index = i;
                    snprintf(nested.name, sizeof(nested.name), "%s", list->names[i]);
                    char *rendered = render_segment_n(body, body_length, &nested, depth + 1);
                    if (rendered) {
                        buffer_append(&combined, rendered);
                        free(rendered);
                    }
                }
                replacement = buffer_take(&combined);
            } else if (parse_loop_header(header, "hardware_apply::for(", variable, sizeof(variable)) ||
                parse_loop_header(header, "hardware_apply::forall(", variable, sizeof(variable))) {
                bool include_required = strstr(header, "forall(") != NULL;
                string_buffer combined;
                buffer_init(&combined);
                const name_list *lists[2] = {
                    include_required ? context->required_hardware : NULL,
                    context->applied_hardware
                };
                size_t index = 0;
                for (size_t part = 0; part < 2; part++) {
                    const name_list *list = lists[part];
                    for (size_t i = 0; list && i < list->count; i++) {
                        if (part == 1 && include_required &&
                            list_has(context->required_hardware, list->names[i])) continue;
                        render_context nested = *context;
                        snprintf(nested.loop_name, sizeof(nested.loop_name), "%s", variable);
                        nested.loop_index = index++;
                        snprintf(nested.name, sizeof(nested.name), "%s", list->names[i]);
                        char *rendered = render_segment_n(body, body_length, &nested, depth + 1);
                        if (rendered) {
                            buffer_append(&combined, rendered);
                            free(rendered);
                        }
                    }
                }
                replacement = buffer_take(&combined);
            } else {
                char *conditional = strstr(header, "::if");
                if (conditional && conditional[4] == '\0') {
                    *conditional = '\0';
                    trim(header);
                    const char *module_name = strcmp(header, "module_name") == 0
                        ? context->name : header;
                    replacement = context->modules && list_has(context->modules, module_name)
                        ? render_segment_n(body, body_length, context, depth + 1)
                        : strdup("");
                } else {
                    char *applied = strstr(header, "::applied");
                    if (!applied || applied[9] != '\0') {
                    snprintf(manager_error, sizeof(manager_error),
                        "Unknown template block '%s'", header);
                    break;
                    }
                    *applied = '\0';
                    trim(header);
                    if (list_has(context->applied_hardware, header) ||
                        list_has(context->required_hardware, header)) {
                        replacement = render_segment_n(body, body_length, context, depth + 1);
                    } else {
                        replacement = strdup("");
                    }
                }
            }
        } else {
            char *module_delimiter = strstr(header, "::");
            if (strcmp(header, "module_get(i)") == 0 ||
                strncmp(header, "module_get(", 11) == 0) {
                const char *start = strchr(header, '(');
                const char *end = strrchr(header, ')');
                if (!start || !end || end <= start + 1) {
                    fail("Invalid module_get index");
                    break;
                }
                char index_text[64];
                size_t length = (size_t)(end - start - 1);
                if (length >= sizeof(index_text)) {
                    fail("module_get index is too long");
                    break;
                }
                memcpy(index_text, start + 1, length);
                index_text[length] = '\0';
                trim(index_text);
                size_t index = 0;
                if (!evaluate_index(index_text, context, &index)) break;
                if (!context->modules || index >= context->modules->count) {
                    snprintf(manager_error, sizeof(manager_error),
                        "module_get index %zu is out of bounds (module count: %zu)",
                        index, context->modules ? context->modules->count : 0);
                    break;
                }
                replacement = strdup(context->modules->names[index]);
            } else if (strcmp(header, "hardware_applied_get(i)") == 0 ||
                strncmp(header, "hardware_applied_get(", 21) == 0) {
                const char *start = strchr(header, '(');
                const char *end = strrchr(header, ')');
                if (!start || !end || end <= start + 1) {
                    fail("Invalid hardware_applied_get index");
                    break;
                }
                char index_text[64];
                size_t length = (size_t)(end - start - 1);
                if (length >= sizeof(index_text)) {
                    fail("Hardware index is too long");
                    break;
                }
                memcpy(index_text, start + 1, length);
                index_text[length] = '\0';
                trim(index_text);
                size_t index = 0;
                if (!evaluate_index(index_text, context, &index)) break;
                if (!context->applied_hardware || index >= context->applied_hardware->count) {
                    snprintf(manager_error, sizeof(manager_error),
                        "hardware_applied_get index %zu is out of bounds (applied hardware count: %zu)",
                        index, context->applied_hardware ? context->applied_hardware->count : 0);
                    break;
                }
                replacement = strdup(context->applied_hardware->names[index]);
            } else if (module_delimiter) {
                *module_delimiter = '\0';
                trim(header);
                const char *member = module_delimiter + 2;
                trim((char *)member);
                const char *resolved_module_name = header;
                if (strncmp(header, "module_get(", 11) == 0) {
                    const char *start = strchr(header, '(');
                    const char *end = strrchr(header, ')');
                    if (start && end && end > start + 1) {
                        char index_text[64];
                        size_t len = (size_t)(end - start - 1);
                        memcpy(index_text, start + 1, len);
                        index_text[len] = '\0';
                        trim(index_text);
                        size_t index = 0;
                        if (evaluate_index(index_text, context, &index) &&
                            context->modules && index < context->modules->count) {
                            resolved_module_name = context->modules->names[index];
                        }
                    }
                } else if (strcmp(header, "module_name") == 0) {
                    resolved_module_name = context->name;
                }
                if (strncmp(member, "(", 1) == 0 && member[strlen(member) - 1] == ')') {
                    char index_text[64];
                    size_t length = strlen(member) - 2;
                    if (length >= sizeof(index_text)) {
                        fail("Module index is too long");
                        break;
                    }
                    memcpy(index_text, member + 1, length);
                    index_text[length] = '\0';
                    trim(index_text);
                    size_t index = 0;
                    if (!evaluate_index(index_text, context, &index)) break;
                    if (!context->modules || index >= context->modules->count) {
                        snprintf(manager_error, sizeof(manager_error),
                            "module_name index %zu is out of bounds (module count: %zu)",
                            index, context->modules ? context->modules->count : 0);
                        break;
                    }
                    replacement = strdup(context->modules->names[index]);
                } else {
                    replacement = render_module_code(resolved_module_name, member);
                }
            } else {
                replacement = render_variable(header, context);
            }
        }
        if (replacement) {
            char *expanded = is_block ? replacement : replacement;
            if (!is_block) {
                char *recursive = render_segment(expanded, context, depth + 1);
                free(expanded);
                expanded = recursive;
            }
            if (expanded) {
                buffer_append(&output, expanded);
                free(expanded);
            }
        }
        cursor = tag_end;
    }
    if (manager_error[0]) {
        free(output.data);
        return NULL;
    }
    return buffer_take(&output);
}

static char *render_segment_n(const char *input, size_t length,
    const render_context *context, size_t depth) {
    char *slice = malloc(length + 1);
    if (!slice) {
        fail("Out of memory");
        return NULL;
    }
    memcpy(slice, input, length);
    slice[length] = '\0';
    char *rendered = render_segment(slice, context, depth);
    free(slice);
    return rendered;
}


char *template_render_text(const char *input, const render_context *context) {
    return render_segment(input, context, 0);
}
