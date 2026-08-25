// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE

#include <synapse/core.h>

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void) {
    assert(synapse_ascii_casecmp("Files", "files") == 0);
    assert(synapse_fuzzy_score("sf", "Synapse Files") > 0);
    assert(synapse_fuzzy_score("zz", "Synapse Files") == 0);
    assert(synapse_parse_bool("YES") == 1);
    assert(synapse_parse_bool("off") == 0);

    char text[] = "  value \n";
    assert(strcmp(synapse_trim(text), "value") == 0);

    char *json = NULL;
    size_t json_size = 0;
    FILE *stream = open_memstream(&json, &json_size);
    assert(stream != NULL);
    synapse_json_string(stream, "a\n\"b");
    assert(fclose(stream) == 0);
    assert(json_size == strlen("\"a\\n\\\"b\""));
    assert(strcmp(json, "\"a\\n\\\"b\"") == 0);
    free(json);

    char root[] = "/tmp/libsynapse-core-test.XXXXXX";
    assert(mkdtemp(root) != NULL);
    char nested[SYNAPSE_PATH_MAX];
    char file[SYNAPSE_PATH_MAX];
    assert(snprintf(nested, sizeof(nested), "%s/a/b", root) > 0);
    assert(snprintf(file, sizeof(file), "%s/state.txt", nested) > 0);
    assert(synapse_mkdir_p(nested, 0700) == 0);
    static const char payload[] = "atomic\n";
    assert(synapse_atomic_write(file, payload, sizeof(payload) - 1, 0600) == 0);
    size_t size = 0;
    char *loaded = synapse_read_file(file, 64, &size);
    assert(loaded != NULL && size == sizeof(payload) - 1);
    assert(memcmp(loaded, payload, size) == 0);
    free(loaded);

    assert(unlink(file) == 0);
    assert(rmdir(nested) == 0);
    char parent[SYNAPSE_PATH_MAX];
    assert(snprintf(parent, sizeof(parent), "%s/a", root) > 0);
    assert(rmdir(parent) == 0);
    assert(rmdir(root) == 0);
    puts("libsynapse-core tests: PASS");
    return 0;
}
