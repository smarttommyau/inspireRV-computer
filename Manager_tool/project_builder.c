#define _POSIX_C_SOURCE 200809L

#include "manager_internal.h"
#include "project_builder.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUILD_LOG_LIMIT 6000

static bool ensure_directory(const char *path, char *error, size_t error_size) {
    struct stat status;
    if (stat(path, &status) == 0) {
        if (S_ISDIR(status.st_mode)) return true;
        snprintf(error, error_size, "Build path is not a directory: %.700s", path);
        return false;
    }
    if (errno != ENOENT || mkdir(path, 0755) != 0) {
        snprintf(error, error_size, "Cannot create build directory %.700s: %.150s",
            path, strerror(errno));
        return false;
    }
    return true;
}

static bool find_template_hex(const char *project_path, char *image_path,
    size_t image_path_size, char *error, size_t error_size) {
    char template_root[PATH_MAX];
    if (!append_path(template_root, sizeof(template_root), project_path, "template")) {
        snprintf(error, error_size, "Generated project path is too long");
        return false;
    }
    DIR *directory = opendir(template_root);
    if (!directory) {
        snprintf(error, error_size, "Cannot open generated template directory: %.700s",
            strerror(errno));
        return false;
    }

    size_t image_count = 0;
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL) {
        if (!safe_name(entry->d_name)) continue;
        char template_directory[PATH_MAX];
        char candidate[PATH_MAX];
        struct stat status;
        if (!append_path(template_directory, sizeof(template_directory),
                template_root, entry->d_name) ||
            lstat(template_directory, &status) != 0 || !S_ISDIR(status.st_mode) ||
            !append_path(candidate, sizeof(candidate), template_directory, "template.hex") ||
            lstat(candidate, &status) != 0 || !S_ISREG(status.st_mode)) continue;
        if (++image_count == 1) {
            if (strlen(candidate) >= image_path_size) {
                closedir(directory);
                snprintf(error, error_size, "Template image path is too long");
                return false;
            }
            strcpy(image_path, candidate);
        }
    }
    if (closedir(directory) != 0) {
        snprintf(error, error_size, "Cannot finish reading generated template directory");
        return false;
    }
    if (image_count != 1) {
        snprintf(error, error_size, image_count
            ? "Generated project has multiple template.hex images"
            : "Build completed but no template.hex image was produced");
        return false;
    }
    return true;
}

static bool find_module_hex(const char *project_path, char *image_path,
    size_t image_path_size, char *error, size_t error_size) {
    char makefile_path[PATH_MAX];
    if (!append_path(makefile_path, sizeof(makefile_path), project_path, "Makefile")) {
        snprintf(error, error_size, "Generated project path is too long");
        return false;
    }
    FILE *makefile = fopen(makefile_path, "rb");
    if (!makefile) {
        snprintf(error, error_size, "Cannot open generated project Makefile: %.700s",
            strerror(errno));
        return false;
    }
    char line[256];
    char module_name[MAX_NAME] = {0};
    while (fgets(line, sizeof(line), makefile)) {
        const char prefix[] = "FIRMWARE_MODULE := ";
        if (strncmp(line, prefix, sizeof(prefix) - 1) != 0) continue;
        size_t length = strcspn(line + sizeof(prefix) - 1, "\r\n");
        if (length < sizeof(module_name)) {
            memcpy(module_name, line + sizeof(prefix) - 1, length);
            module_name[length] = '\0';
        }
        break;
    }
    bool read_error = ferror(makefile);
    int close_result = fclose(makefile);
    if (read_error || close_result != 0) {
        snprintf(error, error_size, "Failed reading generated project Makefile");
        return false;
    }
    if (!safe_name(module_name)) {
        snprintf(error, error_size, "Generated project has no valid FIRMWARE_MODULE target");
        return false;
    }
    char modules_root[PATH_MAX], module_directory[PATH_MAX], filename[MAX_NAME + 5];
    struct stat status;
    int length = snprintf(filename, sizeof(filename), "%s.hex", module_name);
    if (length < 0 || (size_t)length >= sizeof(filename) ||
        !append_path(modules_root, sizeof(modules_root), project_path, "modules") ||
        !append_path(module_directory, sizeof(module_directory), modules_root, module_name) ||
        !append_path(image_path, image_path_size, module_directory, filename) ||
        lstat(image_path, &status) != 0 || !S_ISREG(status.st_mode)) {
        snprintf(error, error_size, "Build completed but module firmware image was not produced");
        return false;
    }
    return true;
}

static bool read_make_output(FILE *log, char *output, size_t output_size) {
    if (!output || output_size == 0) return false;
    output[0] = '\0';
    if (fflush(log) != 0 || fseek(log, 0, SEEK_SET) != 0) return false;
    size_t limit = output_size - 1;
    if (limit > BUILD_LOG_LIMIT) limit = BUILD_LOG_LIMIT;
    size_t length = fread(output, 1, limit, log);
    if (ferror(log)) return false;
    output[length] = '\0';
    if (length == limit && !feof(log)) {
        static const char truncated[] = "\n[build output truncated]";
        size_t marker_length = sizeof(truncated) - 1;
        if (output_size > marker_length + 1) {
            size_t start = length + marker_length < output_size
                ? length : output_size - marker_length - 1;
            memcpy(output + start, truncated, marker_length + 1);
        }
    }
    return true;
}

static bool run_make(const char *project_path, char *output, size_t output_size,
    char *error, size_t error_size) {
    if (output && output_size > 0) output[0] = '\0';
    FILE *log = tmpfile();
    if (!log) {
        snprintf(error, error_size, "Cannot create temporary build log: %.150s", strerror(errno));
        return false;
    }
    pid_t child = fork();
    if (child < 0) {
        snprintf(error, error_size, "Cannot start make: %.150s", strerror(errno));
        fclose(log);
        return false;
    }
    if (child == 0) {
        if (dup2(fileno(log), STDOUT_FILENO) < 0 || dup2(fileno(log), STDERR_FILENO) < 0) {
            _exit(126);
        }
        fclose(log);
        execlp("make", "make", "-C", project_path, (char *)NULL);
        dprintf(STDERR_FILENO, "Cannot execute make: %s\n", strerror(errno));
        _exit(127);
    }

    int status;
    while (waitpid(child, &status, 0) < 0) {
        if (errno == EINTR) continue;
        snprintf(error, error_size, "Cannot wait for make: %.150s", strerror(errno));
        fclose(log);
        return false;
    }
    bool output_read = read_make_output(log, output, output_size);
    bool log_closed = fclose(log) == 0;
    if (!output_read || !log_closed) {
        snprintf(error, error_size, "Cannot read the Make build output log");
        return false;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) return true;

    if (WIFEXITED(status)) {
        snprintf(error, error_size, "make failed with exit code %d", WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        snprintf(error, error_size, "make was terminated by signal %d", WTERMSIG(status));
    } else {
        snprintf(error, error_size, "make did not complete successfully");
    }
    return false;
}

static bool copy_to_temporary(const char *source_path, const char *temporary_path,
    char *error, size_t error_size) {
    FILE *source = fopen(source_path, "rb");
    if (!source) {
        snprintf(error, error_size, "Cannot open built image: %.700s", strerror(errno));
        return false;
    }
    FILE *destination = fopen(temporary_path, "wb");
    if (!destination) {
        snprintf(error, error_size, "Cannot write build output: %.700s", strerror(errno));
        fclose(source);
        return false;
    }

    unsigned char buffer[16384];
    bool ok = true;
    size_t count;
    while ((count = fread(buffer, 1, sizeof(buffer), source)) > 0) {
        if (fwrite(buffer, 1, count, destination) != count) {
            ok = false;
            break;
        }
    }
    if (ferror(source)) ok = false;
    if (fclose(source) != 0) ok = false;
    if (fclose(destination) != 0) ok = false;
    if (!ok) {
        unlink(temporary_path);
        snprintf(error, error_size, "Failed while copying the built firmware image");
    }
    return ok;
}

bool build_generated_project(const char *root, const char *project_name,
    char *artifact_path, size_t artifact_path_size, char *build_output,
    size_t build_output_size, char *error, size_t error_size) {
    if (!build_output || build_output_size == 0) {
        snprintf(error, error_size, "Build output message buffer is unavailable");
        return false;
    }
    if (build_output && build_output_size > 0) build_output[0] = '\0';
    if (!safe_name(project_name)) {
        snprintf(error, error_size, "Invalid project name");
        return false;
    }
    int artifact_length = snprintf(artifact_path, artifact_path_size,
        "firmware/build/%s/output.hex", project_name);
    if (artifact_length < 0 || (size_t)artifact_length >= artifact_path_size) {
        snprintf(error, error_size, "Build output path buffer is too small");
        return false;
    }

    char firmware_path[PATH_MAX], projects_path[PATH_MAX], project_path[PATH_MAX];
    char project_makefile[PATH_MAX], build_root[PATH_MAX], build_path[PATH_MAX];
    char output_path[PATH_MAX];
    char temporary_path[PATH_MAX];
    if (!append_path(firmware_path, sizeof(firmware_path), root, "firmware") ||
        !append_path(projects_path, sizeof(projects_path), firmware_path, "project_codes") ||
        !append_path(project_path, sizeof(project_path), projects_path, project_name) ||
        !append_path(project_makefile, sizeof(project_makefile), project_path, "Makefile") ||
        !append_path(build_root, sizeof(build_root), firmware_path, "build") ||
        !append_path(build_path, sizeof(build_path), build_root, project_name) ||
        !append_path(output_path, sizeof(output_path), build_path, "output.hex")) {
        snprintf(error, error_size, "Generated project or build path is too long");
        return false;
    }
    struct stat status;
    if (lstat(project_path, &status) != 0 || !S_ISDIR(status.st_mode) ||
        stat(project_makefile, &status) != 0 || !S_ISREG(status.st_mode)) {
        snprintf(error, error_size, "Generated project or its Makefile does not exist");
        return false;
    }
    if (!ensure_directory(build_root, error, error_size) ||
        !ensure_directory(build_path, error, error_size) ||
        !run_make(project_path, build_output, build_output_size, error, error_size)) return false;

    char template_root[PATH_MAX], image_path[PATH_MAX];
    if (!append_path(template_root, sizeof(template_root), project_path, "template")) {
        snprintf(error, error_size, "Generated project path is too long");
        return false;
    }
    bool has_template = lstat(template_root, &status) == 0;
    if ((!has_template && errno != ENOENT) ||
        !(has_template
            ? find_template_hex(project_path, image_path, sizeof(image_path), error, error_size)
            : find_module_hex(project_path, image_path, sizeof(image_path), error, error_size))) {
        return false;
    }
    int written = snprintf(temporary_path, sizeof(temporary_path),
        "%s.tmp.%ld", output_path, (long)getpid());
    if (written < 0 || (size_t)written >= sizeof(temporary_path)) {
        snprintf(error, error_size, "Temporary build output path is too long");
        return false;
    }
    if (!copy_to_temporary(image_path, temporary_path, error, error_size)) return false;
    if (rename(temporary_path, output_path) != 0) {
        int saved_errno = errno;
        unlink(temporary_path);
        snprintf(error, error_size, "Cannot publish firmware output: %.700s",
            strerror(saved_errno));
        return false;
    }
    return true;
}
