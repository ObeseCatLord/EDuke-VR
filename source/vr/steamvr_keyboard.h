// SPDX-License-Identifier: GPL-2.0-only
#pragma once

// SteamVR's on-screen keyboard for the game's text fields. OpenXR has no keyboard, so this talks to
// SteamVR through OpenVR's overlay interface, loaded at run time from the installed SteamVR (no
// library ships with the game). Without SteamVR it does nothing.
namespace eduke_xr
{
// Called once per frame. runtimeIsSteamVR: the OpenXR runtime is SteamVR. wantOpen: a text field is
// taking typed text. Typed characters (8 = backspace, 13 = enter) are passed to typeChar.
void steamvrKeyboardUpdate(bool runtimeIsSteamVR, bool wantOpen, char const *description, unsigned maxChars,
                           void (*typeChar)(char));
void steamvrKeyboardShutdown();
void steamvrKeyboardSetLog(void (*log)(char const *message));
}
