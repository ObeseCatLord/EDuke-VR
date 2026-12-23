# EDuke32 VR development journal

## 2026-10-15 — reference and baseline

- User goal: full VR port of pinned EDuke32, RazeXR implementation reference, final single-pass stereo, working multiplayer. Current deliverable: investigated plan, Astra senior review, first implementation.
- EDuke32 source: r10669 ec5824db8, exact supplied archive. SHA256 f292e2c69f7f3453dd145d19ce1c114bd7136a8a9cf5b9b6641525fd53fa56c5. Baseline Git commit 72120ae.
- RazeXR reference: caa96be6d80f2ab74fce4b945d54eeda39c3fc20. Its current HEAD omits the Raze engine subtree; b9fb2bf removes it. Preserve history for renderer reference. Android wrapper implements two-layer swapchain/multiview attachments, but does not establish complete single-pass scene rendering.
- Route: incremental native source port, keep EDuke simulation, CON behavior, Polymost/Polymer, assets and ENet. Linux desktop OpenXR/Monado first available validation target; headset/platform preference requested asynchronously.
- Environment: Linux x86_64, SDL2 2.32.72; native make build succeeds; OpenXR loader/headers 1.1.60; Monado v25.1.0-847-g6b41c5b39; NVIDIA GL4.6 supports GL_OVR_multiview2 and ARB_shader_viewport_layer_array. Xvfb's llvmpipe is a different GL driver; use SDL_VIDEODRIVER=x11 explicitly for isolated game automation.
- Knowledge-base queries for EDuke32 and RazeXR returned no field note. um scan misclassified the installed game from an unrelated raze.pk3; source proves Build engine.
- Lab: owned World Tour assets used read-only; disposable -usecwd directories under work/lab; no installed game content modified. No save/profile migration required. Monado uses a private XDG_RUNTIME_DIR in work/runtime, not the user's active service. Xvfb :94 for game input tests.
- Baseline build: make -j8 eduke32, NETCODE defaults 1; succeeds with existing compiler warnings. Native level loads E1L1 from GRP-only -g path. Adding the whole World Tour directory loads loose CON with Linux case-sensitive /maps/E1L1.map mismatch; use GRP-only baseline.
- Native listen-server/client: -server -port 24583 -v1 -l1 -s1 and -connect 127.0.0.1:24583 both enter E1L1 after initial snapshot. Action/convergence/reconnect not yet proven. Dedicated baseline SIGSEGV before join; under investigation.
- Do not skip drawframe_do on shouldRender=false: input sampling lives there and tick input depends on g_frameJustDrawn. Do not loop G_DrawRooms per eye without handling CON events/interpolation/haptics/visibility side effects.
- Single-pass risk: Polymost screen-space domost clipping plus GL_ALWAYS opaque order cannot safely be reused from one eye or naively unioned. Need correctness oracle before optimization.
- Senior reviewer /root/senior_architecture launched explicitly gpt-6-astra/xhigh; effective model and effort verified from its own local turn metadata. No raw session telemetry exported.

## Next

Synthesize senior review into docs/vr/PLAN.md with dispositions and test gates; implement the approved first bounded runtime/render slice. Treat diagnostic success separately from game-world VR and multiplayer completion.

## Implemented and verified

- Added source/vr shared Runtime/standalone runner; strict desktop OVR multiview2, native GLX binding, exact eye projection submission, two-layer swapchain and pre-release pixel validation. Added opt-in diagnostic at SDL presentation, with XR shutdown before context/library teardown.
- Native and XR builds pass. XR objects default to obj-xr; native objects remain obj. Default→XR→default builds tested without cleaning; only XR-linked executable depends on libopenxr_loader.
- Standalone simulated Monado/null-compositor test submitted 12 single-pass frames. Native EDuke-context test submitted 60 with only first-frame readback and Khronos core validation enabled; no validation errors observed. Left/right images contain distinct geometry with ~3.6-pixel horizontal centroid difference in the inspected capture. This is diagnostic geometry, not Duke-world stereo.
- Native dedicated crash reproduced under GDB at RIP=0; retained assembly identifies uninitialized ExtGetTime in CONTROL_GetInput. G_ClearFIFO now skips only device polling for dedicated mode, retaining all state reset. New tools/vr/smoke_dedicated.py proves level entry and 8-second survival; does not claim multiplayer gameplay.
- Native listen/dedicated clients remain on Waiting for server after map load. Source trace identifies a ping barrier and readiness-order cycle: Net_ReceiveNewGame calls map entry before assigning ClientPlayerReady; map entry waits, while snapshots are discarded until ready. This alone does not prove the missing ping response. Do not blanket-bypass synchronization; next work needs exact packet/mode evidence and a join-path ordering fix.
- Xvfb llvmpipe advertises OVR but Monado swapchain multiview FBO is incomplete on that driver/runtime combination. NVIDIA actual EDuke context passes. No production fallback or driver-specific workaround added without diagnosis.
- Final bounded Astra/xhigh correctness review performed; all three findings adopted (GPU completion before swapchain destruction, config-isolated objects, tracking-invalid Idle). Recovery injection and physical headset tests remain open.
- Requested archive and RazeXR clone now live as sibling deliverables under outputs; archive checksum unchanged. No publication performed, no game data committed.

## 2026-10-15 — first actual room stereo and snapshot correction

- Corrected the earlier multiplayer diagnosis: the ping barrier does release. A causal wire trace found Net_SendWorldUpdate passed the address of a buffer pointer to ENet instead of the buffer. The one-line correction restores valid world-update packets and advancing revisions. All provisional readiness changes and temporary wire traces were removed. Listen/dedicated startup and dedicated reconnect pass; native client roof/gameplay input captures were inspected. Broader gameplay/convergence remains open.
- A fresh verified Astra/xhigh senior design review deleted two proposed visibility prepasses and avoided an opaque-engine snapshot. Implemented two native opaque renders, one stable sprite-union animation transaction, two masks renders reconstructed from ordered logical wall IDs. Per-eye sprite membership propagates to generated weapons/chat/shadows, and pristine animated slots are restored before each eye.
- Shared Runtime frame lifecycle now supports diagnostic, per-eye world rendering, layer readback and desktop mirroring. SDL retains context/session ownership. No alternate renderer, protocol or simulation was added.
- First actual 960x600-per-eye E1L1 world capture submitted 60 frames on simulated Monado/NVIDIA. Skyline/roof/masked fence/explosion appear in both layers with stereo separation. This is the two-pass correctness reference; final world single-pass remains required.
- Independent Astra/xhigh correctness review caught rigid-pose position/orientation disagreement, right-eye camera/aspect leakage to CON, camera preparation's debug clears, and stale transient sprites on failure. Adopted fixes and added bounded failure injection. Numeric mixed-pose/asymmetric projection check passes 1000 cases.
- Native/XR builds pass. Shared standalone 12-frame and native-context 60-frame multiview diagnostics still pass, and native post-diagnostic weapon/HUD/world image was inspected.
- Mixed native dedicated-server/XR-client join and replacement/reconnect now each submit 60 world frames and distinct eye readbacks. Initial harness timing began while the startup menu was open; it now skips the intro with native -nologo and waits for the existing ClientPlayerReady transition before timing. An explicit synchronization log supports that test without changing order. Movement image changes inspected; combat/map/convergence and broaderclientmatrix remain open.

- Final uninstrumented world 60-frame, both abort-boundary regressions and standalone 12-frame multiview/core-validation tests pass. All temporary frame/session traces removed. Final sources committed as 7060173 (world) and 589bf62 (snapshot/harness baseline); final harness startup timing refinement follows.
- Final harness uses -nologo, waits for level synchronization and lets the finite startup-menu fade finish before Escape. Final uninstrumented mixed join/reconnect and native listen gameplay tests pass; both XR joins retain 60-frame eye captures. Private Monado and owned games/Xvfb stopped.

## 2026-10-16 — restricted opaque world single-pass

- Fresh Astra/xhigh senior design review narrowed collection to typed already-resolved native inputs/final vertices, independent eye clipping/order and isolated replay state. Preserved native material resolution, GL_ALWAYS, persistent streaming and CON ownership; no renderer/protocol replacement.
- Verified actual EDuke-context native GLSL120 fragment linkage with OVRmultiview2 GLSL410 vertex. Added opt-in bounded indexed-ART opaque collection/replay and same-frame two-pass retry before animation; masks remain per eye.
- Added source-generated portal map and stock-CON counter wrapper, matched-target native capture and strict differential harness. Zero-IPD/native and asymmetric-IPD/two-pass comparisons pass exactly, with CON14/14/14. Unequal coverage preserves incompatible visibility values and uses eye-only packets with exact images.
- Fresh verified Astra/xhigh implementation review found replay-init error leakage/partial object publication. Adopted atomic initialization/owned error cleanup and tested one queued GL error + VBO failure; fallback and later replay pass without duplicate callbacks.
- Single-pass remains restricted: 18 paired calls for zero pose, 30 for rotated/asymmetric equal coverage; unequal coverage has 60 eye-only calls and no draw savings. Two CPU traversals/duplicate geometry remain; no performance claim.
- E1L1 sky explicitly falls back. Native dedicated/XR client join and reconnect still each produce 60 stereo frames/distinct layers with visible movement input. Combat/maps/convergence remain open. Native/XR builds pass. Full port goal active.

## 2026-10-16 — native sky / NPOT opaque multiview

- Read-only native-source investigation located flat-sky admission and the exact native sky-Z recursion. Reused all native panel/UV/material logic. Added scoped packet classification and color-mask preservation for the depth-only companion; ordinary masked geometry stays outside opaque qualification.
- Real LA sky tile91 has non-power-of-two height. Existing packet/native fragment already carry the four NPOT values, so the adapter now admits valid native NPOT state instead of adding shader/material logic.
- Added ceiling/floor sky variants with nonzero panning, explicit depth/panning cvars, exact raw per-layer depth capture and complete/nonconstant depth checks. Zero ceiling/depth/panning, rotated ceiling with depth/panning disabled, unequal floor/depth, and ordinary room regressions pass exact color/depth comparisons; callback counts match their appropriate native/two-pass references.
- Fresh explicitly verified Astra/xhigh correctness review found no actionable issue in the final bounded diff. Native and XR builds pass. Real E1L1 emits opaque multiview on 59/60 startup frames; one texture-mutation frame uses reference rendering before animation. Kept measured coverage visible rather than treating all 60 as paired.
- Native dedicated/XR client joins and reconnect retain 60 stereo frames with new opaque coverage reporting. Initial strict 59 minimum run measured 58/2 then 59/1 and failed; repeat measured 59/1 both and passed. Asset mutation also occurs later in gameplay; no all-frames/performance claim. Kept the failed threshold evidence and variable coverage explicit.
- Investigated the next ordinary mask phase in native engine sorting/drawpoly. Plan reuses the same collector with captured native alpha/blend/depth/color states. Preserve post-animation semantics: no new sort, no callback repeats, no opaque regeneration after CON on generic recovery. Fresh design review required before implementation.

## 2026-10-16 — native ordered mask/sprite multiview

- Fresh verified Astra/xhigh senior review approved one phased collector and native sort, adding explicit pre-draw/post-draw recovery and begin-before-camera preparation. MASK retains native alpha/blend/depth/color state, equal-depth groups and per-eye ordering; models/voxels/alternate direct paths reject before entry.
- Added same-frame native mask recovery from pristine once-animated sprites and wall IDs. No opaque rerender after CON. Partial mask replay errors consume the animated frame and stop XR. Collection snapshots prove no eye RGB/depth writes before commit.
- Exact native/two-pass RGB and depth fixtures pass for animated indexed ART masks, cutoff .25, translucent masked wall and sprites, equal-depth color/depth passes, asymmetric stereo and unequal coverage. CON counts14/112/14 stay identical. Late-right rejection, queued GLerror, pre-draw and post-first-draw replay faults pass their distinct recovery tests.
- Fresh Astra correctness review caught a redundant exit accounting reset unbinding restored samplers; deleted it. Separate verified Astra follow-up approved the final preflight skip and animated fixture. A speculative general animation-clock API was deferred for lack of a demonstrated drift path.
- Actual E1L1 final first60frames: opaque59, masks58, complete world multiview58. Mixed native dedicated/XR initial join and reconnect each render60frames with59complete multiview frames and distinct eye layers; owned movement input visibly changes gameplay. Streaming/reference phases remain and broader multiplayer/headset/controller gates are still open.
- Native/XR full builds and Python/diff checks pass. No protocol or simulation change in this slice. Full VR goal remains active.

## 2026-10-16 — OpenXR controller actions into native gameplay

- One OpenXR action set with simple/Touch/Index/WMR profile suggestions, physical action activity, predicted-time grip/aim spaces and lifecycle cleanup. Index remote-device simulation supplies actual runtime actions; other profiles remain untested on hardware.
- Native control/menu snapshot merges preserve existing button clearing, repeat, analog settings, CON and unchanged network input_t. Frame acquisition/input now happens once in both game and title/demo loops; auxiliary room draws cannot acquire another frame. Session generation checks prevent stale input/frame use after shutdown.
- Fresh verified Astra/xhigh design review rejected mouse-driven snap turning, caught the separate title/demo owner and required runtime focus rather than desktop focus. Smooth turn uses native joystick units. Implementation review prompted earlier demo frame closure and LastSeenInput activity marking.
- Real simulated-controller gameplay, title menus, action deactivation/reconnect, private runtime focus/IO transitions and native video reset pass. Native dedicated server independently observes movement/fire/ammo/release for initial and replacement XR clients using their actual assigned slots.
- Native/XR builds, exact animated-mask stereo color/depth/CON regression and 12-frame core-validated standalone multiview pass. Actual headset UI/tracked aiming/haptics/full render and multiplayer matrices remain required. Full VR goal stays active.

## 2026-10-16 — first headset cold-menu/console plane

- Fresh verified Astra/xhigh senior review selected the existing projection array, one native UI capture and staged opaque cold menus before transparent HUD. Explicit final-owner arming prevents nested swaps from submitting partial frames; auxiliary room draws and mode/extent changes cancel safely.
- Added opt-in EDUKE32_XR_UI=1 opaque cold-menu/console presentation: reusable RGBA8/depth-stencil capture, actual predicted VIEW pose, one multiview plane draw, full native desktop mirror and existing frame finish. No new swapchain, loop, protocol or UI callback replay.
- Main found/fixed frame theft by native auxiliary/premap room draws: intended game/demo owners arm a world draw and its entry consumes permission before native callbacks. Nested draws cannot take it.
- Fresh verified Astra code review caught fatal treatment of temporary pose invalidity, unwanted UI startup dependencies, and viewport/cache disagreement. Adopted nonfatal cancellation, lazy resources and native-final viewport preservation; removed unused saved GL state. Extra fresh review hit the agent-thread limit; main verified fixes and faults directly.
- Actual cold menu60-frame, injected invalid-pose/partial-viewport/nested-swap, console/resize and native game transition checks pass under core validation. Desktop/native UI pixels match exactly; native flat and XR menu callback counts60/60 agree. Exact world RGB/depth/CON and native server-authority join/replacement regressions remain passing.
- Full transparent headset HUD/weapons, full-eye effects, tracked aim/haptics, broad camera/material/platform and multiplayer matrices remain required. Full VR goal remains active.


## 2026-10-16 — native ART headset weapon/HUD overlay

- Extended the reviewed single capture path with UI=2 transparent native weapon/HUD/in-game-menu presentation over existing stereo eyes. Native UI and CON callbacks execute once; a single multiview plane serves both eyes. Desktop UI remains full size.
- Preserved source-over coverage, opaque alpha-zero texels and native alpha-test visibility. Unsupported custom blend/model HUD paths cancel before native continuation. Shared native color correction and a named full-eye tint adapter retain dim/fade order and peripheral world effects.
- Extended owner lifetime without another XR lifecycle; submission serial receipts exclude canceled world images. Native window extent changes recreate existing runtime at committed ordinary frame boundaries.
- Actual GPU proof covers transparent overlaps, opaque index255 ART, unchanged world depth, corrected/clamped full-eye tint, in-game menu/save thumbnail, nested swaps, temporary pose loss and resize. Callback counts match separate native runs, including the extra native thumbnail room/readback on framebuffer0.
- Exact animated-mask stereo, cold-menu/console and mixed native server/XR controller movement/fire/release/replacement regressions pass. Native/XR/standalone builds pass. Main follows prior verified Astra target-A design; a fresh implementation review remains unavailable due agent-thread capacity.
- Native 2D weapon placement is provisional. Authoritative tracked aim, 3D weapon alignment/haptics/settings, broad camera/material/platform coverage, real hardware and the full multiplayer matrix remain required; full VR goal stays active.


## 2026-10-16 — native authoritative tracked orientation

- Investigated RazeXR historical shot override and EDuke native input/absolute player updates. Kept native shot authority and wire format; no temporary player-state replacement or local-only shot hook.
- Added opt-in right/left/head orientation into native angle updates, with applied-offset body/view separation, body-oriented movement and crosshair projection from native authority. Shared actual VIEW pose/calibration with rendering; native 2D weapon presentation remains provisional.
- Pose/source loss gates fire and held recovery while preserving native look ownership. Runtime testing caught and fixed legacy centering returning during unavailable poses. Vertical pose reaches native pitch clamp; yaw wrap and backward-hand forward movement pass.
- Existing calibration rebases across recreated LOCAL/session coordinates; action validity/buttons still invalidate on generation change. Actual HMD/controller divergence plus native window resize preserves server aim and both eye directions at the new extent.
- Controlled local map/CON fixtures prove all three aim sources through the native server build's unchanged RPG simulation and far-wall impact, plus actual stereo HUD/crosshair captures. Initial fixture lacked enough native player starts; join helper also incorrectly sent Escape in already-entered user-map gameplay. Fixed only fixture/setup, with observed native menu context.
- Fresh Astra design request hit retained agent-thread capacity. Main verified the implementation against preceding native-authority architecture requirements. Full tracked weapon placement/origin, haptics/settings, full rendering/physics/platform and multiplayer matrices remain required; full VR goal stays active.


## 2026-10-16 — controller-attached native ART weapon

- Reused existing UI texture/owner/program sequentially for preceding head UI, tracked weapon and following head HUD. No new framebuffer/resource lifecycle, scene renderer, player-state override or packets.
- Native weapon callbacks/animation run once; face spit/scuba remain head-relative. Left/right aim source and unavailable-pose suppression are supported. Card scale/pivot and foreground policy remain provisional.
- Actual eye pixels match an independent ray/plane/native-texture oracle in ten scenarios. Final HUD plus full-eye native tint/dim also matches independently; both raw depth layers remain byte-identical. Native flat callback references match, including save auxiliary counts.
- Stronger nested test cancels inside the weapon capture via a real unarmed native presentation, then recovers to60 world/HUD submissions. Initial frame-number barrier assumed a particular cold-upload fallback; corrected to observe an actual multiview draw instead.
- Renderer/HUD/menu regressions and tracked native-server RPG impact/session-recreation pass with attached weapon enabled. Native/XR/standalone builds and standalone12-frame validation pass. Fresh Astra request again hit retained-thread capacity; no substitute review.
- Investigated exact-size native movement updates and body-sector shot helpers. Added concrete authority follow-through to PLAN.md; independent physical hand-origin/full-pitch/collision replication remains next, not replaced by this visual card. Full port goal stays active.

## 2026-10-16 — negotiated hand-origin native RPG

- Added an optional acknowledged14-byte tail to the existing native movement/fire update; base version/input layouts and legacy peers remain supported. Common native validation constrains reach/direction, expires stale samples and gates held recovery. No extra pose service, player simulation or actor packet.
- Actual server RPGs use traced/resolved hand origins across portals and blocking/glancing walls, with full physical direction through vertical. Native autoaim/events/damage remain; opt-in physical3D velocity normalization is explicit. The attached ART card previews the same local constraint; actual static server origins independently predict its GPU pixels.
- Fourteen gameplay/legacy cases plus seven malformed actual-ENet cases pass. Native enemy collision/damage/death replicates. Timeout uses only the owned client's SIGSTOP, observes server expiry and proves release/repress recovery.
- Real client actor observation exposed a stale cached player-sprite binding dropping RPG fields/linkage; actual snapshot identity and native list updates fix it. Real sparse0,2 peer fixture exposed inventory indexing by record ordinal; server36/client44 becomes36/36 after using native record player IDs.
- Exact animated-mask color/depth/CON, HUD/console, menu resize and prior non-hand orientation/native-server/session-recreation regressions pass. Native/XR/standalone builds,12-frame core validation and Python/diff checks pass; private runtime stopped.
- Updated protocol/invariants, plan, review disposition, provenance and bounded evidence. Fresh explicitly selected Astra/xhigh follow-up remains unavailable at retained-thread capacity; no substitute review. Ordinary RPG only, full-pitch world/single-pass completion, other weapons and broad multiplayer/platform qualification remain open; full goal remains active.

## 2026-10-16 — native full-vector hitscan and readiness repair

- Extended existing hand authority to qualified pistol/shotgun/chaingun/grow at native prefire/final-hit helpers. One local sector/ray context preserves native CON/random/damage/impact; finite local spread supports vertical and arbitrary ranges. Shared actual/default projectile feature mapping keeps firing/card/crosshair eligibility together.
- Fresh verified Astra/xhigh design review caught accurate-probe/autoaim overloading, tangent singularities, forced-slope postfire sign and custom projectile presentation. Main adopted those fixes; fresh implementation review hit retained-thread capacity, no substitute.
- Actual client player binding alternated between visible bootstrap identities3/8193. Reopened the boundary: self-contained native actor fields at initial/rebase revisions remove the unequal-baseline mismatch; subsequent packets still delta. No new identity packet/player simulation.
- Owned debugger and maximum-counter native reproduction exposed byte pingcnt greater-than wait hanging despite real replies. Compare for change including wrap and bound reliable requests to native tick rate. Exact fault now reaches60 stereo frames and real hits.
- Final compatibility audit separated RPG mask1 from optional hitscan mask3. Actual RPG-only server retains RPG firing and movement while unsupported new-client hitscan is suppressed; core-only prototype client cannot gain server hand-hitscan merely by sending a valid tail.
- 22 hitscan cases and14 regression/capability groups pass: native impacts/events/ammo/damage/growth/switch/decal, analytic spread, real native reference, sparse inventory/inputs, old native peers, RPG expiry and exact stereo RGB/depth/callbacks. Native/XR builds and Python/diff checks pass; private runtime stopped. Actual eye images and before/after native growth are visually inspected and bounded evidence saved.
- Other weapon families, remote muzzle presentation, full-pitch world/full single-pass coverage and complete multiplayer/camera/platform/comfort qualification remain required; full goal remains active.

### Freezer/shrinker native hand authority
- Reused native EDuke32 projectile/bounce/freeze/shrink and actor replication;
  common constrained hand origin plus speed644/768 full-vector velocity, native
  freezer -32 Z bias and bounce budget retained. Tracked shrinker spawns on server.
- Removed arbitrary XY backoff for zero-horizontal-speed ceiling/floor impacts
  and the vertical RPG explosion; actual retained before/after evidence agrees.
- 12 current-build projectile cases plus7 RPG/hitscan/sparse/SPS regressions pass.
  Four historical peer cases passed but are no longer a user requirement.
- Fresh review unavailable at retained thread capacity; main verification only.
- User clarified built-in multiplayer is the foundation, older peers not required,
  and requested a proper projected world-space aiming crosshair as the next slice.

### Projected world-space aiming crosshair and private test isolation
- User requested world-space aiming: one native collision point, independent
  eye projection, world depth testing, wall/sector alignment and native ART
  anchor. Native event/size/color/toggle/cancel and desktop draw remain.
- Reused sequential capture and its single multiview draw; no fake actor,
  shader program, texture, frame owner, protocol or duplicate weapon simulation.
- 15 actual native-server/XR reticle cases plus9 regressions pass. Independent
  world-point error<6.6e-7 NDC, GPU pixel error<=1, world depth unchanged, actual
  decoration occludes24 marker coverage pixels per eye. Real server hits agree.
- User requested private tests. Added explicit hidden drawable mode, suppressed
  native startup log/dialogs and disabled fullscreen/mouse capture/gamma changes.
  First isolation trial caught a separate GTK server log window; fixed that path.
  Final15 cases verify no mapped game/server window and no game desktop focus.
- Updated earlier panel/weapon test oracles for the new native-segment boundary;
  native events/weapon ray-plane and exact animated-mask proofs still pass.
- No fresh independent review at retained agent capacity; main verification.
  Full port/SPS/multiplayer goal remains active, with older peers out of scope.


### Native PvP and driver-fault checkpoint
- Native dedicated +flat/XR clients pass actual pistol kill/frag/death, native
  Use respawn and recovered movement/fire in both victim roles. XR held fire
  remains suppressed through reset until release/new press.
- Corrected the existing native spawn packet's old-position copy offset. Actual
  before/after payloads prove the repair; packet size/receiver/ENet are retained.
- Added test-only late readbacks from the existing acquired HUD/stereo frame
  and a private two-client PvP fixture, without a new combat/reset state machine.
- NVIDIA Xid51/154 occurred after the two good runs. Later graphics failures
  and final harness edits are unqualified; GPU tests and all owned runtimes are
  stopped. A trial streaming fallback was removed from production source.
- Fresh independently verified Astra/xhigh review accepts the packet fix and
  catches score-regression and fixed-ammo harness issues; both corrected with
  passing CPU observation tests. Unqualified dual-runtime/fallback branches removed.
- Native/XR CPU builds pass. Complete two-VR/host/map/loss qualification,
  remaining weapons, full-pitch/full SPS/camera/platform work remain open.


### Native level transitions and recovered GPU qualification
- Moved native dedicated stdin dispatch into its reachable branch; restored
  multiplayer map/changelevel through active native settings/loading/messages.
  Strict numeric validation, client authority rejection, canonical map names
  and a failed-load broadcast guard preserve the existing architecture.
- Repeated transitions exposed stale reserved sprites spawning as old-map
  actors and stale client scratch indices deleting new-map actors. Excluded
  STAT_NETALLOC in both native spawn passes and reset scratch metadata at load.
- Added GPU-denied native two-client tests with real SDL controls, CPU F12,
  every-player sprite/sector/world checks across later snapshots, both client
  roles, reconnect, empty-server late join and malformed-to-valid recovery.
- Actual private XR transitions pass native authority, held-trigger reset,
  movement/fire replication and distinct late submitted stereo captures.
- Fresh explicitly selected and metadata-verified Astra/xhigh review accepted
  the narrow fixes and required stronger ownership/recovery gates; adopted.
- Following user authorization and verified reboot/recovery, one private MEDIUM
  priority Monado runtime passes final PvP roles, reconnect/inventory, world
  reticle occlusion and exact animated-mask single-pass pixel/depth regressions.
  No new driver faults observed; previous fault cause remains unresolved.

## 2026-12-12 — v1.0.2

* Reviewed the shared VR HUD, inventory and input paths across Duke, Ion Fury, the expansions and total conversions. Software XR checks covered pause layout, wheels, medkit dispatch, fanning, wrist map and model selection.
* SeriousTC now distinguishes scripting state owned by each player from shared world state. Added co-op regression scenes for a VR client and desktop peer. The first test caught variant sharing failing on a full ammo slot. Repeated with real scripted pickups, NETRICSA discovery checks, a boss reference, level change and respawn.
* Checked the nine main map loads with server commands and two public-network client connections to an ARM64 dedicated server. The campaign still needs end-to-end human playtesting. No physical headset validation in this pass.
* Built the platform bundles separately from the unchanged shared voxel asset. Development and testing assisted by Codex.
* Follow-up Dunes check reproduced a stuck camera when the nearest player changed. Bound the camera to its viewer, synchronized its movement lock, and checked that the VR player could move away while both clients reported a released camera.

## 2026-12-15 — VR interactions and Steam events

- Held models now trace map geometry independently of shot collisions. A stationary Ion Fury controller near a spawned enemy previously produced 18 frames of stepped pullback. The repeat produced none.
- Both eyes use the same head heading for the local reflection. Tested facing a mirror while rotating the controller in Ion Fury.
- Software Monado checks covered left-handed haptics, swing inputs in Demon Throne, contact in Ion Fury, close phone use and primary fire after changing levels.
- With Steam disabled, the event logger registered World Tour's three cameos, commentary playback, hookah use and five kills from a single shot.
- These checks used simulated poses. New changes still need physical headset verification. Development and testing assisted by Codex.

## 2026-12-16 — v1.0.4

- Steer the Road Ripper by gripping and turning the handlebars or using the stick.
- Improved visibility of mod meshes with mixed face directions in VR and corrected reflected player orientation.
- Reworked wrist readouts, softened HUD movement and adjusted widescreen menus and dialogue. Press X and Y together for Home on mod tip screens.
- Improved grip poses and swing detection, corrected duplicate paired models and added a glow when the Demon Throne shield is blocking.
- Updated the Serious Sam TC models and increased the size of the Loverboy. Added grip inspection and adjustment tools for mod authors.
- Added co-op respawns near the death location with a safe fallback and a way to skip the Serious Sam TC opening sequence.

## 2026-12-22 — v1.0.5

- Hands now wrap around the grip of every weapon, with natural thumbs and the index finger on the trigger. Trip mines are held as a bar.
- Slimmed the over-thick stocks of 29 AMC Squad and Demon Throne weapons so a hand fits around them.
- Fixed the previous weapon staying stuck in the hand, left-handed triggers and weapon wheels, and swings registering while a menu is open.
- Multiplayer: hardened the game against malformed network data, and fixed map votes, levels that ended while a player was still loading, and new players inheriting the last player's weapons.
- Demon Throne: the bow is held in the off hand. Take the arrow with the main hand, pull it back and let go.
- Clearer Serious Sam TC weapon wheel variants and rescaled Classic models.
- Checked on Linux with simulated controllers. The Windows and ARM builds were compiled but not played.
