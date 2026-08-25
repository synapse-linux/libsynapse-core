// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef LIBSYNAPSE_CORE_H
#define LIBSYNAPSE_CORE_H

#include <stddef.h>
#include <stdio.h>

#define SYNAPSE_CORE_VERSION "0.1.0-alpha.1"
#define SYNAPSE_PATH_MAX 4096

void synapse_json_string(FILE *out, const char *value);
char *synapse_read_file(const char *path, size_t limit, size_t *size_out);
int synapse_mkdir_p(const char *path, unsigned mode);
int synapse_atomic_write(const char *path, const void *data, size_t size, unsigned mode);
const char *synapse_xdg_config_home(char *buffer, size_t size);
const char *synapse_xdg_state_home(char *buffer, size_t size);
int synapse_ascii_casecmp(const char *left, const char *right);
int synapse_fuzzy_score(const char *query, const char *text);
char *synapse_trim(char *text);
int synapse_parse_bool(const char *text);

#endif
