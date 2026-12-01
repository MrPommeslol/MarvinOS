#include "user.h"

static User root_user = { "root", PERM_ROOT };
User *current_user = &root_user; // hier fehlt noch logik, zum testen Root als Permission

bool user_has_permission(const User *user, uint8_t required)
{
    if (user == nullptr)          return false;
    if (user->level == PERM_ROOT) return true;
    return user->level >= required;
}