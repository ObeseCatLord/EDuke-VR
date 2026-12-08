// SPDX-License-Identifier: GPL-2.0-only
#pragma once
// "Solid pickup" held weapons: a pickup tile extruded into a solid model at run time (vrfat.cpp).
struct XRFatInfo { float length=0.f, thickness=0.f; int vertices=0; };
// The model id of tile's solid pickup, its grip on the hold pose whose palm joint is at palm (metres, model axes:
// +X forward, +Y right, +Z up); -1 when the tile cannot be made into one. Built once per picture and cached.
int G_XRFatModel(int tile, float const palm[3], XRFatInfo *info=nullptr);
// The thickness setting (vr_fatwidth, 0.25-3, 1 = the picture's own proportion), read by vrfat.cpp.
float G_XRFatWidth();
