#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""The Mods menu's game switch, in VR, from a release layout (run under software_xr_lab.py).

Builds a play folder like the player's ("EDuke VR": the release unpacked beside the games) inside the work
directory: linux/eduke32-vr and linux/eduke32-vr-amc (copies of --binary / --binary-amc), data/ (games.txt, the
game profiles, the shipped mods, a model set), play.sh and play-game.sh (make_personal_bundle.py's scripts), and a
link to every game folder in --games (AMC Squad, which writes into its folder, as a folder of links), plus a loose
user map (--loose-map). With --fury-stub the Ion Fury model build is a short stand-in script (prints progress,
sleeps, leaves no models). Then:

  play.sh vr (Duke 3D at its title menu)  ->  the laser points at "Mods" in the main menu and pulls the trigger
  ->  the list (every game found; captured)  ->  the laser picks --target  ->  the confirm prompt (trigger)
  ->  the game quits and the same process becomes the chosen game (its log says so; its executable is checked)

Prints a JSON result. Poses are found from the game's own pointer log (EDUKE32_XR_TEST_MENU_POINTER).
"""
import argparse, json, os, re, shutil, sys, time
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(REPO / 'package/vr'))
from monado_remote import Remote, Vec2    # noqa: E402
from smoke_world import CONFIG            # noqa: E402
from smoke_multiplayer import X11         # noqa: E402
from smoke_xr_scene import quat           # noqa: E402
import make_personal_bundle as mpb        # noqa: E402

POINTER = re.compile(r'VR menu pointer: hand=(\d) hit=(\d) u=(-?[\d.]+) v=(-?[\d.]+) mouse=(-?\d+),(-?\d+) click=(\d) menu=(-?\d+) entry=(-?\d+)')
LISTED = re.compile(r'Mods:   (\S+) +(.*?)(?: \(running\))?  \[(.*)\]')

FURY_STUB = '''#!/usr/bin/env python3
# Lab stand-in for build_fury_pack.py: says what it does, takes a few seconds, builds nothing.
import sys, time
print("stub build_fury_pack:", " ".join(sys.argv[1:]), flush=True)
for step in range(1, 6):
    print(f"stub: building Ion Fury weapon models, step {step}/5", flush=True)
    time.sleep(2)
print("stub: done (no models: this is the lab stand-in)", flush=True)
'''


def build_tree(args, root):
    root.mkdir(parents=True)
    (root / 'linux').mkdir()
    shutil.copy2(args.binary, root / 'linux/eduke32-vr')
    if args.binary_amc:
        shutil.copy2(args.binary_amc, root / 'linux/eduke32-vr-amc')
    data = root / 'data'
    data.mkdir()
    shutil.copy2(REPO / 'package/vr/games.txt', data / 'games.txt')
    mpb.copy_games(data / 'games')
    mpb.copy_mods(data / 'mods')
    (data / 'vrpacks').mkdir()
    if args.pack_dir:
        (data / 'vrpacks' / args.pack_dir.name).symlink_to(args.pack_dir.resolve())
    if args.grp and args.grp_at == 'data':
        (data / 'grp').mkdir()
        (data / 'grp/DUKE3D.GRP').symlink_to(args.grp.resolve())
    elif args.grp:
        # Where EDuke32 finds a GRP by itself (the start folder): play.sh then names no game.
        (root / 'DUKE3D.GRP').symlink_to(args.grp.resolve())
    mpb.write(root / 'play.sh', mpb.SH_PLAY, True)
    mpb.write(root / 'play-game.sh', mpb.SH_GAME, True)
    if args.fury_stub:
        stub = root / 'voxelbuilder/package/vr/build_fury_pack.py'
        stub.parent.mkdir(parents=True)
        stub.write_text(FURY_STUB)
    for entry in sorted(args.games.iterdir()):
        # Only the game folders (a release may be unpacked there too: its own files are not games).
        if entry.name in args.skip or not entry.is_dir() or entry.name in ('data', 'linux', 'linux-arm64', 'windows', 'voxelbuilder', 'licenses'):
            continue
        if entry.name == 'amcsquad_522':
            # AMC Squad keeps saves and settings in its own folder: links to its files in a writable folder.
            for inner in entry.resolve().iterdir():
                if inner.is_dir() and (inner / 'AMCSQUAD.GRP').exists():
                    game = root / entry.name / inner.name
                    game.mkdir(parents=True)
                    for item in inner.iterdir():
                        if item.is_file() and item.suffix.lower() in ('.cfg', '.ini'):
                            shutil.copy2(item, game / item.name)
                        else:
                            (game / item.name).symlink_to(item)
                    (game / 'amcsquad.cfg').write_text(CONFIG)
            continue
        (root / entry.name).symlink_to(entry.resolve() if entry.is_symlink() else entry)
    if args.loose_map:
        shutil.copy2(args.loose_map, root / args.loose_map.name)
    (root / 'eduke32.cfg').write_text(CONFIG + f'[Setup]\nVRModelPack = "{args.pack_dir.name if args.pack_dir else ""}"\n')
    (root / 'settings.cfg').write_text('r_precache "0"\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', required=True, type=Path)
    parser.add_argument('--binary-amc', type=Path)
    parser.add_argument('--games', required=True, type=Path, help="the player's play folder (its game folders are linked)")
    parser.add_argument('--grp', type=Path, help='DUKE3D.GRP for data/grp/ (play.sh plays it)')
    parser.add_argument('--grp-at', choices=('data', 'root'), default='data', help='data: data/grp/ (play.sh names it); root: '
                        'the play folder itself, found by EDuke32 (play.sh names no game, as a release without data/grp)')
    parser.add_argument('--pack-dir', type=Path, help='a model set folder linked into data/vrpacks/ and chosen')
    parser.add_argument('--skip', action='append', default=[], help='game folder names not linked')
    parser.add_argument('--loose-map', type=Path, help='a .map put loose in the play folder')
    parser.add_argument('--fury-stub', action='store_true')
    parser.add_argument('--start-game', help='start with play-game.sh FOLDER (a game folder name in --games) instead of play.sh; '
                        'the Mods menu is then opened directly (console xr_menu 706) and the new game is waited for at its menu')
    parser.add_argument('--modstart', action='store_true', help='the launchers\' way in: eduke32-vr -modlist (its output kept), '
                        'then play.sh vr -modstart N for --target (no menu steps)')
    parser.add_argument('--main-menu-entry', type=int, help='with --start-game: open the Mods menu with the laser from the game\'s '
                        'own main menu (its entry number) instead of the console')
    parser.add_argument('--flick', action='store_true', help='in the list, flick the right stick down and up (pages of 6)')
    parser.add_argument('--duke-data', type=Path, help="Duke 3D's own data folder (~/.config/eduke32): its GRPs are linked into the "
                        "lab's (Duke 3D, its add-ons)")
    parser.add_argument('--target', required=True, help='regex for the game name to switch to')
    parser.add_argument('--autostart', metavar='ID=FOLDER', help='"Start in last game" on, with this game (a games.txt id and its '
                        'folder name in --games) as the last one chosen: play.sh must go straight on to it (no menu steps)')
    parser.add_argument('--after', default=r'OpenXR menu presentation: 60 frames',
                        help='regex the new game logs once it is up (after the switch)')
    parser.add_argument('--level', default='1,1', help='episode,level Duke starts in (eye captures need a level; the Mods menu '
                        'opens from the pause menu), or "title"')
    parser.add_argument('--work-dir', required=True, type=Path)
    parser.add_argument('--display', default=':105')
    parser.add_argument('--remote-port', type=int, default=49777)
    parser.add_argument('--timeout', type=int, default=560)
    args = parser.parse_args()

    lab = args.work_dir.resolve() / f'modswitch-{int(time.time())}'
    root = lab / 'EDuke VR'
    build_tree(args, root)
    if args.duke_data:
        user = lab / 'config/eduke32'
        user.mkdir(parents=True)
        for grp in args.duke_data.iterdir():
            if grp.suffix.lower() == '.grp':
                (user / grp.name).symlink_to(grp.resolve())
    if args.autostart and not args.modstart:
        game_id, folder = args.autostart.split('=', 1)
        (root / 'data/modswitch.cfg').write_text(f'last {game_id}|{os.path.realpath(root / folder)}|\nautostart 1\n')
    capture, console = lab / 'capture-request', lab / 'console-request'
    env = dict(os.environ, DISPLAY=args.display, SDL_VIDEODRIVER='x11', SDL_AUDIODRIVER='dummy',
               EDUKE32_XR_CAPTURE_REQUEST=str(capture), EDUKE32_XR_CONSOLE_REQUEST=str(console),
               EDUKE32_XR_TEST_MENU_POINTER='1', EDUKE32_VR_VOXEL_BUILD='0', XDG_DATA_HOME=str(lab / 'xdg'),
               XDG_CONFIG_HOME=str(lab / 'config'))
    log_path = lab / 'game.log'
    result = {'passed': False, 'play_folder': str(root), 'captures': [], 'steps': []}
    deadline = time.monotonic() + args.timeout
    text = lambda: log_path.read_text(errors='replace')
    import subprocess
    level = [] if args.level == 'title' else ['-v' + args.level.split(',')[0], '-l' + args.level.split(',')[1], '-s1']
    if args.modstart:
        listing = subprocess.run([str(root / 'linux/eduke32-vr'), '-usecwd', '-modlist'], cwd=root, env=env, capture_output=True,
                                 text=True, timeout=120)
        result['modlist'] = listing.stdout
        result['modlist_stderr_lines'] = len(listing.stderr.splitlines())
        number = next((m[0] for m in re.findall(r'^ ?(\d+)\) (.*)$', listing.stdout, re.M) if re.search(args.target, m[1])), None)
        result['modstart'] = number
        args.autostart = args.autostart or 'modstart'
    if args.modstart and result.get('modstart'):
        launch = ['bash', str(root / 'play.sh'), 'vr', '-usecwd', '-nologo', '-noautoload', '-modstart', result['modstart']]
    elif args.start_game:
        # The game's own folder (one level down for AMC Squad and Demon Throne: where its GRP is).
        start = root / args.start_game
        for inner in [start, *sorted(start.iterdir())]:
            if inner.is_dir() and any(f.suffix.lower() == '.grp' for f in inner.iterdir()):
                start = inner; break
        launch = ['bash', str(root / 'play-game.sh'), str(start.resolve()), 'vr', '-usecwd', '-nologo', '-noautoload']
    else:
        launch = ['bash', str(root / 'play.sh'), 'vr', '-usecwd', '-nologo', '-noautoload', *level]
    process = subprocess.Popen(launch,
                               cwd=root, env=env, stdin=subprocess.DEVNULL, stdout=log_path.open('w'), stderr=subprocess.STDOUT)
    remote = None

    def wait(predicate, seconds):
        limit = min(deadline, time.monotonic() + seconds)
        while not predicate():
            if process.poll() is not None:
                raise RuntimeError('game exited')
            if time.monotonic() > limit:
                return False
            time.sleep(.1)
        return True

    def note(what, ok=True, **extra):
        result['steps'].append(dict(step=what, ok=bool(ok), **extra))
        if not ok:
            raise RuntimeError(what)

    def game_pid():
        for entry in Path('/proc').iterdir():
            try:
                if entry.name.isdigit() and int((entry / 'stat').read_text().rsplit(') ', 1)[1].split()[1]) == process.pid:
                    return int(entry.name)
            except (OSError, ValueError, IndexError):
                pass
        return None

    def pointer(after):
        """The newest pointer line logged after `after` (text offset)."""
        found = POINTER.findall(text()[after:])
        return found[-1] if found else None

    def aim(yaw, pitch, settle=1.2):
        hand = remote.packet.right
        hand.pose.position.x, hand.pose.position.y, hand.pose.position.z = .2, 1.3, -.35
        hand.pose.orientation = quat(yaw, pitch, 0)
        remote.send()
        mark = len(text())
        time.sleep(settle * .3)
        # The pointer logs twice a second: the second line after the move has the new pose.
        wait(lambda: len(POINTER.findall(text()[mark:])) >= 2, settle + 5)
        return pointer(mark)

    def seek(menu, entry, u_goal):
        """Aim the right laser at `entry` of `menu`: yaw toward the column (u), then pitch down the list."""
        yaw = 0.0
        for _ in range(6):
            p = aim(yaw, 10)
            if not p or p[1] != '1':
                yaw += 3; continue
            u = float(p[2])
            if abs(u - u_goal) < .03:
                break
            yaw -= (u_goal - u) * 60   # about 60 degrees across the panel; negative yaw turns right
        # Down the list until the pointer is over the entry, on until it leaves: aim at the middle of that band.
        inside = []
        for pitch in [x * .5 for x in range(50, -60, -1)]:
            p = aim(yaw, pitch, .9)
            hit = p and p[1] == '1' and int(p[7]) == menu and int(p[8]) == entry
            if hit:
                inside.append(pitch)
            elif inside or (p and p[1] == '0' and pitch < 0):
                break
        if not inside:
            return None
        # (Past the last entry the hover stays on it: an entry is about four steps tall.)
        inside = inside[:4]
        pitch = (inside[0] + inside[-1]) / 2
        # Hover follows the pointer moving onto an entry: come back down from the entry above.
        aim(yaw, inside[0] + 1.5, .9)
        p = aim(yaw, pitch, .9)
        return (yaw, pitch, p) if p and int(p[7]) == menu and int(p[8]) == entry else None

    def trigger():
        hand = remote.packet.right
        hand.trigger_value, hand.trigger_click = 1.0, True
        remote.send(); time.sleep(.5)
        hand.trigger_value, hand.trigger_click = 0.0, False
        remote.send(); time.sleep(.6)

    def shot(name):
        stem = lab / name
        capture.write_text(str(stem) + '\n')
        wait(lambda: not capture.exists(), 60)
        time.sleep(2)
        result['captures'].append(str(stem) + '-left.ppm')

    try:
        if args.autostart:
            # The first process only hands over: the game named in modswitch.cfg starts in its place.
            if not args.modstart:
                note('handed over to the last game', wait(lambda: 'Mods: starting the last game played' in text(), 120))
            note('the last game started', wait(lambda: 'Mods: started by the Mods menu as' in text(), 120))
            start = text().rfind('Mods: started by the Mods menu as')
            result['started_line'] = text()[start:].splitlines()[0]
            pid = game_pid()
            result['new_exe'] = os.readlink(f'/proc/{pid}/exe') if pid else None
            note('new game up', wait(lambda: re.search(args.after, text()[start:]) is not None, 300))
            result['passed'] = True
            raise StopIteration
        up = 'OpenXR menu presentation: 60 frames' if args.level == 'title' or args.start_game else 'OpenXR world oracle: 60 frames'
        note('first game up', wait(lambda: up in text(), 300))
        pid = game_pid()
        result['first_pid'] = pid
        result['first_exe'] = os.readlink(f'/proc/{pid}/exe') if pid else None
        remote = Remote(args.remote_port).__enter__()
        for side in ('left', 'right'):
            hand = getattr(remote.packet, side)
            hand.pose.position.x, hand.pose.position.y, hand.pose.position.z = (-.2 if side == 'left' else .2), 1.3, -.35
            hand.pose.orientation = quat()
        remote.send(); time.sleep(3)
        if args.start_game:
            menu, entry = (0, args.main_menu_entry) if args.main_menu_entry is not None else (None, None)
        elif args.level == 'title':
            # "Mods" in the main menu: New Game, Join Server, Load Game, Mods, ...
            menu, entry = 0, 3
        else:
            # The pause menu (Escape in game): New Game, Join Server, Save Game, Load Game, Mods, ...
            menu, entry = 50, 4
            console.write_text('xr_menu 50\n'); wait(lambda: not console.exists(), 30)
            time.sleep(2)
            shot('pause-menu')
        mark = len(text())
        if menu is None:
            console.write_text('xr_menu 706\n'); wait(lambda: not console.exists(), 30)
        else:
            found = seek(menu, entry, .5)
            note('laser on Mods in the main menu', found, pose=found[:2] if found else None)
            mark = len(text())
            trigger()
        note('Mods list opened', wait(lambda: re.search(r'Mods: \d+ games found', text()) and 'menu=706' in text()[mark:], 120))
        listed = [m for m in LISTED.findall(text())]
        result['listed'] = [{'id': m[0], 'name': m[1], 'where': m[2]} for m in listed]
        wait(lambda: 'Mods: preview of' in text()[mark:] or 'Mods: no preview' in text()[mark:], 60)
        shot('mods-list')
        if args.flick:
            # A right-stick flick pages the list (the laser held still off the list, so hover does not move it).
            aim(-60, 10)
            def stick(y):
                hand = remote.packet.right
                hand.thumbstick = Vec2(0.0, y); hand.thumbstick_touch = True; remote.send(); time.sleep(1.2)
                hand.thumbstick = Vec2(0.0, 0.0); remote.send(); time.sleep(1.5)
                m = len(text()); wait(lambda: len(POINTER.findall(text()[m:])) >= 1, 5)
                p = pointer(m)
                return int(p[8]) if p else None
            before = (POINTER.findall(text()) or [None])[-1]
            first = int(before[8]) if before else None
            down = stick(-1.0)
            up = stick(1.0)
            result['flick'] = {'before': first, 'after_down': down, 'after_up': up}
            note('right-stick flick pages the list', down is not None and first is not None and up is not None
                 and (down - first == 6 or down == len(listed) + 1) and down - up == 6)
        index = next((i for i, m in enumerate(listed) if re.search(args.target, m[1])), None)
        note(f'target {args.target} listed', index is not None, index=index)
        found = seek(706, index + 2, .78)
        note('laser on the target', found, pose=found[:2] if found else None)
        wait(lambda: re.search(r'Mods: (no )?preview (of )?' + re.escape(listed[index][1]), text()[mark:]) is not None, 60)
        time.sleep(2)
        shot('mods-target')
        mark = len(text())
        trigger()
        note('confirm prompt', wait(lambda: 'menu=2206' in text()[mark:], 30))
        shot('mods-confirm')
        mark = len(text())
        trigger()
        if args.fury_stub and re.search(args.target, 'Ion Fury'):
            prep = root / 'data/modswitch-prepare.log'
            ok = wait(lambda: prep.exists() and 'stub: building' in prep.read_text(errors='replace'), 60)
            result['prepare_log'] = prep.read_text(errors='replace') if prep.exists() else None
            time.sleep(3)
            shot('mods-build')
            note('prepare step ran', ok)
        note('switch logged', wait(lambda: 'Mods: switching to' in text()[mark:], 180))
        note('the new game started', wait(lambda: 'Mods: started by the Mods menu as' in text()[mark:], 120))
        start = text().rfind('Mods: started by the Mods menu as')
        pid = game_pid()
        result['new_exe'] = os.readlink(f'/proc/{pid}/exe') if pid else None
        result['same_pid'] = pid == result.get('first_pid', pid)
        line = text()[start:].splitlines()[0]
        result['started_line'] = line
        note('new game up', wait(lambda: re.search(args.after, text()[start:]) is not None, max(30, deadline - time.monotonic() - 20)))
        time.sleep(3)
        try:
            shot('after-switch')
        except RuntimeError:
            pass
        result['passed'] = True
    except StopIteration:
        pass
    except RuntimeError as error:
        result['error'] = str(error)
    finally:
        text_now = text() if log_path.exists() else ''
        result['switch_lines'] = [l for l in text_now.splitlines() if 'Mods:' in l or 'EDuke VR:' in l][-60:]
        if remote:
            remote.close()
        child = game_pid()
        if child:
            try:
                os.kill(child, 15)
            except OSError:
                pass
        if process.poll() is None:
            process.terminate()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill(); process.wait()
        if prep_log := (root / 'data/modswitch-prepare.log'):
            if prep_log.exists() and 'prepare_log' not in result:
                result['prepare_log'] = prep_log.read_text(errors='replace')
    print(json.dumps(result, indent=2))
    return 0 if result['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
