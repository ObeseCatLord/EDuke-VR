// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <cstdint>
#include "vrtiles.h"
// Stock weapons other than the calibrated pistol use one generic held MD3 per
// weapon on reserved tile XRHeldModelTileBase+weapon (no world ART exists).
// Flat builds use them too, for weapons held by 3D player models.
constexpr int32_t XRHeldModelTileBase=XRTile(30020);
#ifdef USE_OPENXR
#include "player.h"
// Called once by each ordinary native display loop, before controls and after
// its intended world draw. Auxiliary room draws never acquire another XR frame.
void G_XRBeginFrame();
void G_XREndFrame();
// Model viewer (-vrmodelview SPEC, tools/vr/modelview.py): after startup, renders the held weapon models
// and hands named by SPEC to image files with the game's own VR model path, without a headset or a
// level, then the game exits with the returned code. Never runs unless the option is given.
extern char g_vrModelViewSpec[260];
int G_XRModelView(char const *specPath);
void G_XRClearInput();
// A fresh press of a skip button (A, B, left grip, menu; the trigger too outside AMC Squad) on either
// controller since the last call: lets VR players skip movies.
bool G_XRSkipPressed();
// G_ResetTimers set the game clock back to 0.
void G_XRClockReset();
// The local player's held weapon is aimed down its sights (eye on the sight line or the weapon brought to it).
bool G_XRSightsAimed();
// The local player shot (a projectile of the held weapon): the held model shows its shot frame.
void G_XRLocalShot(int projecTile, bool offHand);
// In VR, the controller button that does game function `gameFunc` ("LEFT GRIP", "A", "WEAPON WHEEL"...)
// for the game's own button prompts (CON getkeyname / getgamefuncbind); nullptr when not in VR or
// no button does it.
char const *G_XRGameFuncButton(int gameFunc);
void G_XRLogPrompt(int gameFunc, char const *text);
// A flat screen waiting for a button without drawing: show it again and poll the controllers.
void G_XRHoldFlatFrame();
void G_XRResetAim(int playerNum);
bool G_XRBeginWeapon();
void G_XREndWeapon(bool captured);
// The headset world is up with hand-held weapon ART requested: native weapon ART is never drawn on the HUD.
bool G_XRHideHudWeapon();
// Status bar on the wrists (EDUKE32_XR_WRIST_HUD): bracket G_DrawStatusBar; while active the
// status bar uses the mini (alternative) layout so each wrist gets its own half.
bool G_XRBeginWristHud();
void G_XREndWristHud(bool captured);
// Wrist map (vr_wristmap): Begin returns true when the automap should now be drawn into its own
// segment (centred on the screen); End shows it on the left forearm.
bool G_XRBeginWristMap();
void G_XREndWristMap();
// Monke movement (vr_monke): run once per game tick for the local player, after P_ProcessInput.
void G_XRMonkeTick(int playerNum);
int32_t G_XRMonkeDeltaZ(int32_t dz);
bool G_XRMonkeAllowed();   // single player, or the server allows it (mp_monke)
bool G_XRMonkeActive();
bool G_XRMonkeRising();
bool G_XRBeginRestHud();
void G_XREndRestHud(bool captured);
bool G_XRWristHudActive();
enum class XRWeaponFamily { Unsupported, StockPistol, AAPistol, AARpg, StockHeld, HudMapped };
struct XRWeaponPresentation
{
    int32_t palette=0, shade=0, counter=0, reloading=0;
    XRWeaponFamily family=XRWeaponFamily::Unsupported;
};
// Stable asset identity, independent of HUD appearance and animation counters.
XRWeaponFamily P_XRWeaponFamily();
// Read-only native presentation sample; never advances weapon/animation state.
bool P_XRWeaponPresentation(XRWeaponPresentation &sample);
// Generic sample for a weapon whose held model was chosen from its HUD tiles.
bool P_XRMappedPresentation(XRWeaponPresentation &sample);
bool G_XRSuppressWeaponTile(int32_t tile, int32_t uniqueID);
void G_XRUpdateShotInput();
void G_XRApplyAim(input_t &input, bool yawAllowed, bool pitchAllowed);
// Tracked aim owns pitch completely (no stick pitch): native centering is moot.
bool G_XRTrackedPitchOwner();
// Build angle of the tracked head for audio listeners (voice chat); `fallback` outside VR.
int G_XRListenerAngle(int fallback);
// VR 3D models on (vr_models cvar, EDUKE32_XR_MODELS, usemodels); off = native 2D sprites.
bool G_XRModelsEnabled();
#ifdef AMC_BUILD
// AMC build: the VR layer's private tiles are moved to XRTileFirst..XRTileLast. Logs an ERROR naming
// every such tile that already has art, a hightile replacement (or, before the VR model pack loads,
// a model or voxel), since VR would clobber or be clobbered by it. stage names the call site.
void G_XRCheckReservedTiles(char const *stage, bool beforeVRPack);
#endif
// VR settings (cvars) and model sets for the settings menu.
extern int32_t vr_monke, vr_wristmap, vr_hudmode, vr_models, vr_laser, vr_fullbody, vr_lefttrigger, vr_stickclick, vr_stickdown, vr_ptt_button, vr_twohand, vr_ads, vr_menupointer, vr_usedot, vr_ptt_radio, vr_voxeldistance, vr_fatsprites, vr_fatwidth;
extern int32_t vr_foveation, vr_foveation_level, vr_melee, vr_lefthanded, vr_akimbo, vr_fanning;
char const *G_XRFoveationAutoName();   // "Auto (eye-tracked)" on a Steam Frame, else "Auto (off)"
int G_XRModelSetCount();
char const *G_XRModelSetTitle(int index);
int G_XRLoadedModelSet();
int G_XRChosenModelSet();
bool G_XRChooseModelSet(int index);       // records the choice; true if a restart is needed to load it
bool G_XRCanRestartForModelSet();         // a different set is chosen and the launcher can relaunch
bool G_XRRequestModelSetRestart();        // asks the launcher to relaunch with it (then quit the game)
int G_XRMenuPageFlick();                  // right stick flick in a long menu list: -1 page up, 1 page down, 0
void G_XRRegisterCvars();
void G_XRWorldModelToggle(int spriteNum, int picnum);
// A fresh shell casing of the local player is drawn from the held model's ejection port (tag_casing).
void G_XRShellSprite(int spriteNum, tspritetype *t);
// Another game's casings (vrgame.txt "casing TILE"): a projectile of that tile the local player shot is noted,
// then drawn from the port like Duke's (G_XRProfileCasingSprite, for every drawn sprite).
void G_XRNoteCasing(int playerNum, int tile, int spriteNum);
void G_XRProfileCasingSprite(int spriteNum, tspritetype *t);
// Picture-in-picture scope: draws the view through the held weapon's scope (tag_scope) into its lens tile.
void G_XRScopeView(int smoothRatio);
void G_XRDrawWheelPanels(); // 2D wheel icons on a panel at the ring (gadgets; weapons without 3D models)
fix16_t G_XRMovementAngle(fix16_t nativeAngle);
bool G_XRCrosshairPosition(vec2_t &position);
extern int g_xrMirrorHeading, g_xrMirrorView;
bool G_XRQueueScriptQuote(int quote, int shade, int pal, int alpha);
void G_XRFlushScriptQuotes();
bool G_XRQuoteLayer();
void G_XRBeginQuotes();
void G_XREndQuotes();
bool G_XRBeginCrosshair();
void G_XREndCrosshair(bool captured, vec2_t position, int32_t scale, int32_t flags, bool eventOnly);
// Profile `crosshair TILE...`: the game's own reticle sprites are held back during the frame's HUD and
// drawn in the crosshair segment (G_XRCrosshairReplay, inside it) or, if they came after it, in a later
// segment of their own (G_XRCrosshairLate). G_XRCrosshairFrame opens the frame (start of G_DisplayRest).
bool G_XRProfileCrosshairFilter(int32_t sx, int32_t sy, int32_t z, int16_t a, int32_t picnum, int8_t shade, char pal, int32_t stat,
                                uint8_t alpha, uint8_t blend, int32_t cx1, int32_t cy1, int32_t cx2, int32_t cy2, int32_t uniqid);
void G_XRCrosshairFrame();
void G_XRCrosshairReplay();
void G_XRCrosshairLate();
void G_XRArmWorldDraw();
bool G_XRConsumeWorldDraw();
void G_XRBeginMenuPresentation();
void G_XRBeginScreenPresentation();
void G_XRArmMenuPresentation();
void G_XRCancelMenuPresentation();

// Experimental ordinary-room stereo oracle. True means the logical room pass
// was consumed, including failures after animation (never repeat CON effects).
bool G_XRDrawRooms(int32_t smoothRatio);
void G_XRTestAnimationInputs();
void G_XRTestBeginNative();
void G_XRTestCaptureNative();
void G_XRPrepareDesktopBodies(int32_t smoothRatio);   // desktop play: other players' VR bodies (before the masks)
void G_XRDrawDesktopBodies();                         // ... drawn after them
bool G_XRCanAppendSprite(int32_t limit);
void G_XRInheritSprite(int32_t destination, int32_t parent);
#endif
