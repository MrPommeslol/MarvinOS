#pragma once
#include <stdint.h>

enum PermissionLevel : uint8_t
{
    PERM_GUEST = 0,
    PERM_USER = 1,
    PERM_ADMIN = 2,
    PERM_ROOT = 255
};

struct User
{
    const char *name;
    uint8_t level;
};

extern User *current_user;
bool user_has_permission(const User *user, uint8_t required);