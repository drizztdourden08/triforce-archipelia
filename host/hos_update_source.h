/* Where updates come from: this fork's GitHub releases (the one place the repository is named for the game's update check).
   The newest release is asked of GitHub's API: /releases/latest, one object holding "tag_name" (releases are tagged v0.1.0
   and up, this fork's own line, not upstream's). The Triforce Project is still credited in the readme and the licence notes. */
#ifndef HOS_UPDATE_SOURCE_H
#define HOS_UPDATE_SOURCE_H

#define UPDATE_REPO "drizztdourden08/triforce-archipelia"
#define UPDATE_API_HOST "api.github.com"
#define UPDATE_API_PATH "/repos/" UPDATE_REPO "/releases/latest"
#define UPDATE_PAGE "https://github.com/" UPDATE_REPO "/releases"

#define UPDATE_WIDE_(x) L##x
#define UPDATE_WIDE(x) UPDATE_WIDE_(x)

#endif
