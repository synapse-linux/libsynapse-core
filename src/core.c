// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L

#include <synapse/core.h>

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

void synapse_json_string(FILE *out, const char *value) {
    const unsigned char *cursor = (const unsigned char *)(value ? value : "");
    fputc('"', out);
    while (*cursor) {
        unsigned char ch = *cursor++;
        switch (ch) {
        case '"': fputs("\\\"", out); break;
        case '\\': fputs("\\\\", out); break;
        case '\b': fputs("\\b", out); break;
        case '\f': fputs("\\f", out); break;
        case '\n': fputs("\\n", out); break;
        case '\r': fputs("\\r", out); break;
        case '\t': fputs("\\t", out); break;
        default:
            if (ch < 0x20) fprintf(out, "\\u%04x", ch);
            else fputc(ch, out);
        }
    }
    fputc('"', out);
}

char *synapse_read_file(const char *path, size_t limit, size_t *size_out) {
    FILE *file = fopen(path, "rb");
    if (!file) return NULL;

    size_t capacity = 4096;
    if (capacity > limit) capacity = limit;
    char *data = malloc(capacity + 1);
    if (!data) {
        fclose(file);
        errno = ENOMEM;
        return NULL;
    }

    size_t used = 0;
    while (used < limit) {
        if (used == capacity) {
            size_t next = capacity < limit / 2 ? capacity * 2 : limit;
            if (next <= capacity) break;
            char *grown = realloc(data, next + 1);
            if (!grown) {
                free(data);
                fclose(file);
                errno = ENOMEM;
                return NULL;
            }
            data = grown;
            capacity = next;
        }
        size_t count = fread(data + used, 1, capacity - used, file);
        used += count;
        if (count == 0) break;
    }
    if (ferror(file)) {
        int saved = errno ? errno : EIO;
        free(data);
        fclose(file);
        errno = saved;
        return NULL;
    }
    data[used] = '\0';
    fclose(file);
    if (size_out) *size_out = used;
    return data;
}

int synapse_mkdir_p(const char *path, unsigned mode) {
    char copy[SYNAPSE_PATH_MAX];
    size_t length = strlen(path);
    if (length == 0 || length >= sizeof(copy)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    memcpy(copy, path, length + 1);

    for (char *cursor = copy + 1; *cursor; cursor++) {
        if (*cursor != '/') continue;
        *cursor = '\0';
        if (mkdir(copy, (mode_t)mode) != 0 && errno != EEXIST) return -1;
        *cursor = '/';
    }
    if (mkdir(copy, (mode_t)mode) != 0 && errno != EEXIST) return -1;
    return 0;
}

int synapse_atomic_write(const char *path, const void *data, size_t size, unsigned mode) {
    char directory[SYNAPSE_PATH_MAX];
    char temporary[SYNAPSE_PATH_MAX];
    const char *slash = strrchr(path, '/');
    if (!slash || slash == path) {
        errno = EINVAL;
        return -1;
    }
    size_t dir_length = (size_t)(slash - path);
    if (dir_length >= sizeof(directory)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    memcpy(directory, path, dir_length);
    directory[dir_length] = '\0';
    if (synapse_mkdir_p(directory, 0700) != 0) return -1;

    int written = snprintf(temporary, sizeof(temporary), "%s/.tmp-%ld-XXXXXX", directory, (long)getpid());
    if (written < 0 || (size_t)written >= sizeof(temporary)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    int fd = mkstemp(temporary);
    if (fd < 0) return -1;
    if (fchmod(fd, (mode_t)mode) != 0) goto fail;

    const unsigned char *cursor = data;
    size_t remaining = size;
    while (remaining) {
        ssize_t count = write(fd, cursor, remaining);
        if (count < 0) {
            if (errno == EINTR) continue;
            goto fail;
        }
        cursor += (size_t)count;
        remaining -= (size_t)count;
    }
    if (fsync(fd) != 0) goto fail;
    if (close(fd) != 0) {
        fd = -1;
        goto fail_unlink;
    }
    fd = -1;
    if (rename(temporary, path) != 0) goto fail_unlink;
    int dir_fd = open(directory, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir_fd >= 0) {
        (void)fsync(dir_fd);
        close(dir_fd);
    }
    return 0;

fail:
    {
        int saved = errno;
        close(fd);
        errno = saved;
    }
fail_unlink:
    {
        int saved = errno;
        unlink(temporary);
        errno = saved;
    }
    return -1;
}

static const char *xdg_home(const char *environment, const char *suffix, char *buffer, size_t size) {
    const char *configured = getenv(environment);
    if (configured && configured[0] == '/') return configured;
    const char *home = getenv("HOME");
    if (!home || home[0] != '/') {
        errno = ENOENT;
        return NULL;
    }
    int written = snprintf(buffer, size, "%s/%s", home, suffix);
    if (written < 0 || (size_t)written >= size) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    return buffer;
}

const char *synapse_xdg_config_home(char *buffer, size_t size) {
    return xdg_home("XDG_CONFIG_HOME", ".config", buffer, size);
}

const char *synapse_xdg_state_home(char *buffer, size_t size) {
    return xdg_home("XDG_STATE_HOME", ".local/state", buffer, size);
}

int synapse_ascii_casecmp(const char *left, const char *right) {
    const unsigned char *a = (const unsigned char *)left;
    const unsigned char *b = (const unsigned char *)right;
    while (*a && *b) {
        int da = tolower(*a++);
        int db = tolower(*b++);
        if (da != db) return da - db;
    }
    return tolower(*a) - tolower(*b);
}

static int ascii_contains(const char *text, const char *query, size_t *position) {
    if (!*query) {
        if (position) *position = 0;
        return 1;
    }
    size_t text_length = strlen(text);
    size_t query_length = strlen(query);
    if (query_length > text_length) return 0;
    for (size_t i = 0; i + query_length <= text_length; i++) {
        size_t j = 0;
        while (j < query_length && tolower((unsigned char)text[i + j]) == tolower((unsigned char)query[j])) j++;
        if (j == query_length) {
            if (position) *position = i;
            return 1;
        }
    }
    return 0;
}

int synapse_fuzzy_score(const char *query, const char *text) {
    if (!query || !*query) return 1;
    if (!text) return 0;

    size_t position = 0;
    if (ascii_contains(text, query, &position)) {
        int score = 1000 - (int)(position > 500 ? 500 : position);
        if (position == 0) score += 500;
        return score;
    }

    size_t query_index = 0;
    int score = 100;
    int gap = 0;
    for (size_t i = 0; text[i] && query[query_index]; i++) {
        if (tolower((unsigned char)text[i]) == tolower((unsigned char)query[query_index])) {
            query_index++;
            score += gap == 0 ? 20 : 4;
            gap = 0;
        } else {
            gap++;
            if (score > 1) score--;
        }
    }
    return query[query_index] ? 0 : score;
}

char *synapse_trim(char *text) {
    while (*text && isspace((unsigned char)*text)) text++;
    char *end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) end--;
    *end = '\0';
    return text;
}

int synapse_parse_bool(const char *text) {
    return text && (synapse_ascii_casecmp(text, "true") == 0 || strcmp(text, "1") == 0 || synapse_ascii_casecmp(text, "yes") == 0);
}
