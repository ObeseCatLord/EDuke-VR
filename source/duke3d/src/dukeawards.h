// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <cstdint>

namespace DukeAwards
{
void enterLevel();
void look(int player);
bool use(int player, int angle);
void created(int index, int owner);
void damage(int target, int source);
void killed(int target);
struct Attack
{
    uint32_t previous;
    explicit Attack(bool local, int projectile=-1);
    ~Attack();
};
}
