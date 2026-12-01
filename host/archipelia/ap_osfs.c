/* Archipelia: real folders and files (see ap_osfs.h) */
#include "ap_osfs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../hos.h"
#include "../hos_paths.h"
#include "../save_files.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int ap_osfs_game_dir(char *out, size_t cap) {
    char path[MAX_PATH];
    const DWORD n = hos_game_path_a(path, sizeof path);
    if (!n || n >= sizeof path) return 0;
    char *slash = path + n;
    while (slash > path && slash[-1] != '\\' && slash[-1] != '/') slash--;
    if (slash == path) return 0;
    slash[-1] = 0;
    return snprintf(out, cap, "%s", path) < (int)cap;
}

int ap_osfs_mods_dir(char *out, size_t cap) {
    const char *env = getenv("HOS_MODS");
    if (env && *env) return snprintf(out, cap, "%s", env) < (int)cap;
    char game[MAX_PATH];
    return ap_osfs_game_dir(game, sizeof game) && snprintf(out, cap, "%s/mods", game) < (int)cap;
}

int ap_osfs_room_path(void *user, const char *seed_key, char *out, size_t cap) {
    (void)user;
    int first = 0;
    const char *dir = hos_save_files_dir(&first);
    if (dir) return snprintf(out, cap, "%s%carchipelia-%s.txt", dir, strchr(dir, '\\') ? '\\' : '/', seed_key) < (int)cap;
    char game[MAX_PATH], rooms[MAX_PATH + 32];
    if (!ap_osfs_game_dir(game, sizeof game)) return 0;
    snprintf(rooms, sizeof rooms, "%s/archipelia", game);
    CreateDirectoryA(rooms, NULL);
    snprintf(rooms, sizeof rooms, "%s/archipelia/rooms", game);
    CreateDirectoryA(rooms, NULL);
    return snprintf(out, cap, "%s/%s.txt", rooms, seed_key) < (int)cap;
}

static int fs_list(void *user, const char *dir, void (*each)(void *, const char *), void *ctx) {
    (void)user;
    char pattern[MAX_PATH + 4];
    snprintf(pattern, sizeof pattern, "%s/*", dir);
    WIN32_FIND_DATAA fd;
    HANDLE f = FindFirstFileA(pattern, &fd);
    if (f == INVALID_HANDLE_VALUE) return 0;
    do {
        if (strcmp(fd.cFileName, ".") && strcmp(fd.cFileName, "..")) each(ctx, fd.cFileName);
    } while (FindNextFileA(f, &fd));
    FindClose(f);
    return 1;
}

static int fs_rename(void *user, const char *from, const char *to) { (void)user; return MoveFileA(from, to) != 0; }
static int fs_remove(void *user, const char *path) { (void)user; return DeleteFileA(path) != 0; }

static int fs_read(void *user, const char *path, char *buf, size_t cap) {
    (void)user;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    const size_t n = fread(buf, 1, cap, f);
    fclose(f);
    return (int)n;
}

static void fs_log(void *user, const char *text) { (void)user; hos_log("%s", text); }

void ap_osfs_real(ApFs *fs) {
    fs->user = NULL;
    fs->list = fs_list;
    fs->rename = fs_rename;
    fs->remove = fs_remove;
    fs->read = fs_read;
    fs->log = fs_log;
}
