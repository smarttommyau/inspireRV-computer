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

static bool find_template_image(const char *project_path, char *image_path,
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
            !append_path(candidate, sizeof(candidate), template_directory, "template.bin") ||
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
            ? "Generated project has multiple template.bin images"
            : "Build completed but no template.bin image was produced");
        return false;
    }
    return true;
}

static bool find_module_image(const char *project_path, char *image_path,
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
    int length = snprintf(filename, sizeof(filename), "%s.bin", module_name);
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

static bool run_make(const char *project_path, char *error, size_t error_size) {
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
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        fclose(log);
        return true;
    }

    char output[BUILD_LOG_LIMIT + 1];
    size_t output_length = 0;
    if (fflush(log) == 0 && fseek(log, 0, SEEK_SET) == 0) {
        output_length = fread(output, 1, BUILD_LOG_LIMIT, log);
    }
    output[output_length] = '\0';
    fclose(log);
    if (WIFEXITED(status)) {
        snprintf(error, error_size, "make failed with exit code %d%s%.6000s",
            WEXITSTATUS(status), output_length ? ":\n" : "", output);
    } else if (WIFSIGNALED(status)) {
        snprintf(error, error_size, "make was terminated by signal %d%s%.6000s",
            WTERMSIG(status), output_length ? ":\n" : "", output);
    } else {
        snprintf(error, error_size, "make did not complete successfully%s%.6000s",
            output_length ? ":\n" : "", output);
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
    char *artifact_path, size_t artifact_path_size, char *error, size_t error_size) {
    if (!safe_name(project_name)) {
        snprintf(error, error_size, "Invalid project name");
        return false;
    }
    if (artifact_path_size <= strlen("firmware/build/output.bin")) {
        snprintf(error, error_size, "Build output path buffer is too small");
        return false;
    }

    char firmware_path[PATH_MAX], projects_path[PATH_MAX], project_path[PATH_MAX];
    char project_makefile[PATH_MAX], build_path[PATH_MAX], output_path[PATH_MAX];
    char temporary_path[PATH_MAX];
    if (!append_path(firmware_path, sizeof(firmware_path), root, "firmware") ||
        !append_path(projects_path, sizeof(projects_path), firmware_path, "project_codes") ||
        !append_path(project_path, sizeof(project_path), projects_path, project_name) ||
        !append_path(project_makefile, sizeof(project_makefile), project_path, "Makefile") ||
        !append_path(build_path, sizeof(build_path), firmware_path, "build") ||
        !append_path(output_path, sizeof(output_path), build_path, "output.bin")) {
        snprintf(error, error_size, "Generated project or build path is too long");
        return false;
    }
    struct stat status;
    if (lstat(project_path, &status) != 0 || !S_ISDIR(status.st_mode) ||
        stat(project_makefile, &status) != 0 || !S_ISREG(status.st_mode)) {
        snprintf(error, error_size, "Generated project or its Makefile does not exist");
        return false;
    }
    if (!ensure_directory(build_path, error, error_size) ||
        !run_make(project_path, error, error_size)) return false;

    char template_root[PATH_MAX], image_path[PATH_MAX];
    if (!append_path(template_root, sizeof(template_root), project_path, "template")) {
        snprintf(error, error_size, "Generated project path is too long");
        return false;
    }
    bool has_template = lstat(template_root, &status) == 0;
    if ((!has_template && errno != ENOENT) ||
        !(has_template
            ? find_template_image(project_path, image_path, sizeof(image_path), error, error_size)
            : find_module_image(project_path, image_path, sizeof(image_path), error, error_size))) {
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
    strcpy(artifact_path, "firmware/build/output.bin");
    return true;
}
