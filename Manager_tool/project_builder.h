#ifndef PROJECT_BUILDER_H
#define PROJECT_BUILDER_H

#include <stdbool.h>
#include <stddef.h>

#define PROJECT_BUILD_OUTPUT_SIZE 6064

bool build_generated_project(
    const char *repository_root,
    const char *project_name,
    char *artifact_path,
    size_t artifact_path_size,
    char *build_output,
    size_t build_output_size,
    char *error,
    size_t error_size);

#endif
