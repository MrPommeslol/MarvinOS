#pragma once

#define US_FILE              "/boot/user.txt"
#define US_NAME_MAX          32
#define US_PASSWORD_MAX      32
#define US_NO_USER           0
#define US_LOWEST_PERMISSION 255

inline int current_uuid = US_NO_USER;

bool create_user(const char *name, int permission, const char *password);
bool delete_user(int uuid);
int get_current_user(void);
int find_user(int uuid);
int get_uuid(const char *name);
const char *get_username(int uuid);
bool login(const char *name, const char *password);
bool change_user(int uuid, const char *name, const char *password, int permission);
int get_permission(void);
int get_user_permission(int uuid);
bool update_user(int uuid, const char *name, int permission, const char *password);