#pragma once

#include <stdio.h>
#include <stdlib.h>

static inline int emulator_open_html(const char *html_path) {
    char command[1024];
#ifdef _WIN32
    int length = snprintf(command, sizeof(command), "start \"\" \"%s\"", html_path);
#elif defined(__APPLE__)
    int length = snprintf(command, sizeof(command), "open \"%s\"", html_path);
#elif defined(__linux__)
    if (getenv("WSL_INTEROP") != NULL) {
        int length = snprintf(
            command, sizeof(command), "cmd.exe /c start \"\" \"$(wslpath -w %s)\"", html_path);
        if (length < 0 || (size_t)length >= sizeof(command)) {
            return -1;
        }
        return system(command);
    }
    int length = snprintf(command, sizeof(command), "xdg-open \"%s\"", html_path);
#else
    (void)html_path;
    return -1;
#endif

#if defined(_WIN32) || defined(__APPLE__) || defined(__linux__)
    if (length < 0 || (size_t)length >= sizeof(command)) {
        return -1;
    }
    return system(command);
#endif
}
