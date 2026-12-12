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

int ap_osfs_maps_path(const char *name, char *out, size_t cap) {
    char game[MAX_PATH], dir[MAX_PATH + 32];
    if (!ap_osfs_game_dir(game, sizeof game)) return 0;
    snprintf(dir, sizeof dir, "%s/archipelia", game);
    CreateDirectoryA(dir, NULL);
    snprintf(dir, sizeof dir, "%s/archipelia/maps", game);
    CreateDirectoryA(dir, NULL);
    return snprintf(out, cap, "%s/%s", dir, name) < (int)cap;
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

extern const char *hos_user_dir;   /* host/nn_fs.c: the game folder this run plays (a save file's, host/save_files.h) */

/* a file beside this run's saves: <its folder>/<name> (the binding AP_BIND_FILE, the slots AP_SLOTS_FILE) */
static int bind_path(const char *name, char *out, size_t cap) {
    if (!hos_user_dir || !hos_user_dir[0]) return 0;
    return snprintf(out, cap, "%s%c%s", hos_user_dir, strchr(hos_user_dir, '\\') ? '\\' : '/', name) < (int)cap;
}

/* (user: the file's name) */
static int bind_read(void *user, char *buf, size_t cap) {
    char path[MAX_PATH + 64];
    return bind_path((const char *)user, path, sizeof path) ? fs_read(NULL, path, buf, cap) : -1;
}

/* (written beside, then moved over: a binding is never half written) */
static int bind_write(void *user, const char *text) {
    char path[MAX_PATH + 64], tmp[MAX_PATH + 72];
    if (!bind_path((const char *)user, path, sizeof path)) return 0;
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "wb");
    const size_t n = strlen(text);
    int ok = f && fwrite(text, 1, n, f) == n;
    if (f) ok &= fclose(f) == 0;
    ok = ok && MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!ok) hos_log("archipelia: the save file's %s could not be written", path);
    return ok;
}

static int file_io(const char *name, ApBindIo *io) {
    char path[MAX_PATH + 64];
    if (!bind_path(name, path, sizeof path)) return 0;
    io->user = (void *)name;
    io->read = bind_read;
    io->write = bind_write;
    return 1;
}
int ap_osfs_bind_io(ApBindIo *io) { return file_io(AP_BIND_FILE, io); }
int ap_osfs_slots_io(ApBindIo *io) { return file_io(AP_SLOTS_FILE, io); }

int ap_osfs_had_save(void) { return hos_save_files_has_save(hos_user_dir); }

/* (the user folder that holds account.sav, the first one, as host/save_files.c last_saved finds it) */
int ap_osfs_slots_dir(char *out, size_t cap, char *sep) {
    if (!hos_user_dir || !hos_user_dir[0]) return 0;
    *sep = strchr(hos_user_dir, '\\') ? '\\' : '/';
    char pat[MAX_PATH + 96];
    snprintf(pat, sizeof pat, "%s%csave%c*", hos_user_dir, *sep, *sep);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int found = 0;
    do {
        if (fd.cFileName[0] == '.' || !(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || strlen(fd.cFileName) > 40) continue;
        snprintf(pat, sizeof pat, "%s%csave%c%s%caccount.sav", hos_user_dir, *sep, *sep, fd.cFileName, *sep);
        if (GetFileAttributesA(pat) == INVALID_FILE_ATTRIBUTES) continue;
        found = snprintf(out, cap, "%s%csave%c%s", hos_user_dir, *sep, *sep, fd.cFileName) < (int)cap;
        break;
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return found;
}

void ap_osfs_real(ApFs *fs) {
    fs->user = NULL;
    fs->list = fs_list;
    fs->rename = fs_rename;
    fs->remove = fs_remove;
    fs->read = fs_read;
    fs->log = fs_log;
}
