/* Archipelia: the per-save state file. Text, one key per line, written to .tmp then renamed. */
#include "ap_roomfile.h"
#include <stdio.h>
#include <stdlib.h>

#define ROOM_MAX_BYTES (4 << 20)

void ap_roomfile_free(ApRoomFile *f) {
    free(f->unsent);
    free(f->skipped);
    free(f->owed);
    memset(f, 0, sizeof *f);
}

int ap_roomfile_unsent_has(const ApRoomFile *f, int64_t id) {
    for (int i = 0; i < f->n_unsent; i++)
        if (f->unsent[i] == id) return 1;
    return 0;
}

int ap_roomfile_unsent_add(ApRoomFile *f, int64_t id) {
    if (ap_roomfile_unsent_has(f, id)) return 0;
    int64_t *grown = (int64_t *)realloc(f->unsent, (size_t)(f->n_unsent + 1) * sizeof *grown);
    if (!grown) return 0;
    f->unsent = grown;
    f->unsent[f->n_unsent++] = id;
    return 1;
}

int ap_roomfile_unsent_del(ApRoomFile *f, int64_t id) {
    for (int i = 0; i < f->n_unsent; i++) {
        if (f->unsent[i] != id) continue;
        memmove(f->unsent + i, f->unsent + i + 1, (size_t)(f->n_unsent - i - 1) * sizeof *f->unsent);
        f->n_unsent--;
        return 1;
    }
    return 0;
}

int ap_roomfile_skipped_has(const ApRoomFile *f, const char *key) {
    for (int i = 0; i < f->n_skipped; i++)
        if (!strcmp(f->skipped[i], key)) return 1;
    return 0;
}

int ap_roomfile_skipped_add(ApRoomFile *f, const char *key) {
    if (!ap_key_ok(key) || ap_roomfile_skipped_has(f, key)) return 0;
    char(*grown)[13] = (char(*)[13])realloc(f->skipped, (size_t)(f->n_skipped + 1) * 13);
    if (!grown) return 0;
    f->skipped = grown;
    memcpy(f->skipped[f->n_skipped++], key, 13);
    return 1;
}

int ap_roomfile_skipped_del(ApRoomFile *f, const char *key) {
    for (int i = 0; i < f->n_skipped; i++) {
        if (strcmp(f->skipped[i], key)) continue;
        memmove(f->skipped + i, f->skipped + i + 1, (size_t)(f->n_skipped - i - 1) * 13);
        f->n_skipped--;
        return 1;
    }
    return 0;
}

const char *ap_roomfile_owed_key(const ApRoomFile *f, int64_t id) {
    for (int i = 0; i < f->n_owed; i++)
        if (f->owed[i].id == id) return f->owed[i].key;
    return NULL;
}

int ap_roomfile_owed_taken(const ApRoomFile *f, const char *key) {
    for (int i = 0; i < f->n_owed; i++)
        if (!strcmp(f->owed[i].key, key)) return 1;
    return 0;
}

int ap_roomfile_owed_location(const ApRoomFile *f, const char *key) {
    for (int i = 0; i < f->n_owed; i++)
        if (f->owed[i].id > 0 && !strcmp(f->owed[i].key, key)) return 1;
    return 0;
}

/* (the array may move: a key from ap_roomfile_owed_key is good until the next add) */
int ap_roomfile_owed_add(ApRoomFile *f, int64_t id, const char *key) {
    if (!ap_key_ok(key) || ap_roomfile_owed_key(f, id)) return 0;
    ApOwedRec *grown = (ApOwedRec *)realloc(f->owed, (size_t)(f->n_owed + 1) * sizeof *grown);
    if (!grown) return 0;
    f->owed = grown;
    f->owed[f->n_owed].id = id;
    memcpy(f->owed[f->n_owed++].key, key, 13);
    return 1;
}

/* one line: "<key> <value>" */
static void take_line(ApRoomFile *f, char *line) {
    char *value = strchr(line, ' ');
    if (value) *value++ = 0;
    else value = line + strlen(line);
    if (!strcmp(line, "goal_due")) f->goal_due = atoi(value) != 0;
    else if (!strcmp(line, "paused")) f->paused = atoi(value) != 0;
    else if (!strcmp(line, "crashes")) f->crashes = atoi(value) < 0 ? 0 : atoi(value);
    else if (!strcmp(line, "delivering")) {
        if (ap_key_ok(value)) memcpy(f->delivering, value, 13);
    } else if (!strcmp(line, "unsent")) {
        for (char *tok = strtok(value, ","); tok; tok = strtok(NULL, ",")) {
            char *end;
            const long long id = strtoll(tok, &end, 10);
            if (end != tok && !*end) ap_roomfile_unsent_add(f, id);
        }
    } else if (!strcmp(line, "skipped")) {
        for (char *tok = strtok(value, ","); tok; tok = strtok(NULL, ",")) ap_roomfile_skipped_add(f, tok);
    } else if (!strcmp(line, "owed")) {
        for (char *tok = strtok(value, ","); tok; tok = strtok(NULL, ",")) {
            char *end;
            const long long id = strtoll(tok, &end, 10);
            if (end != tok && *end == ':') ap_roomfile_owed_add(f, id, end + 1);
        }
    }
}

int ap_roomfile_load(const char *path, ApRoomFile *out) {
    memset(out, 0, sizeof *out);
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    char *text = (char *)malloc(ROOM_MAX_BYTES + 1);
    const size_t n = text ? fread(text, 1, ROOM_MAX_BYTES, fp) : 0;
    fclose(fp);
    if (!text) return 0;
    text[n] = 0;
    int version = 0;
    for (char *line = text, *next; line && *line; line = next) {
        next = strchr(line, '\n');
        if (next) *next++ = 0;
        const size_t len = strlen(line);
        if (len && line[len - 1] == '\r') line[len - 1] = 0;
        if (!strncmp(line, "version ", 8)) version = atoi(line + 8);
        else if (version == 1) take_line(out, line);
    }
    free(text);
    if (version != 1) {
        ap_roomfile_free(out);
        return 0;
    }
    return 1;
}

static void write_ids(FILE *fp, const ApRoomFile *f) {
    fputs("unsent ", fp);
    for (int i = 0; i < f->n_unsent; i++) fprintf(fp, "%s%lld", i ? "," : "", (long long)f->unsent[i]);
    fputs("\n", fp);
}

static void write_keys(FILE *fp, const ApRoomFile *f) {
    fputs("skipped ", fp);
    for (int i = 0; i < f->n_skipped; i++) fprintf(fp, "%s%s", i ? "," : "", f->skipped[i]);
    fputs("\n", fp);
}

int ap_roomfile_save(const char *path, const ApRoomFile *in) {
    char tmp[1100];
    if (snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp) return 0;
    FILE *fp = fopen(tmp, "wb");
    if (!fp) return 0;
    fputs("version 1\n", fp);
    write_ids(fp, in);
    fprintf(fp, "goal_due %d\npaused %d\n", in->goal_due ? 1 : 0, in->paused ? 1 : 0);
    write_keys(fp, in);
    fputs("owed ", fp);
    for (int i = 0; i < in->n_owed; i++) fprintf(fp, "%s%lld:%s", i ? "," : "", (long long)in->owed[i].id, in->owed[i].key);
    fputs("\n", fp);
    fprintf(fp, "crashes %d\ndelivering %s\n", in->crashes, in->delivering[0] ? in->delivering : "-");
    const int bad = ferror(fp);
    if (fclose(fp) || bad) return remove(tmp), 0;
    /* (a rename onto an existing file fails on Windows: the old file goes first then) */
    if (rename(tmp, path) != 0) {
        remove(path);
        if (rename(tmp, path) != 0) return remove(tmp), 0;
    }
    return 1;
}
