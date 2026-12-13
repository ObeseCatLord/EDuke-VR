#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Scripted VR scene for visual checks (play preset, private software XR).

Run under software_xr_lab.py. Starts E1L1 (or --map) with the play preset and runs a JSON
step list against the Monado remote (a Valve Index pair), capturing both eyes where asked:

  [{"pose": {"right": [x, y, z, yaw, pitch, roll], "left": [...], "head": [...]}},
   {"buttons": {"right": {"trackpad_touch": 1}, "left": {"trigger_value": 1.0}}},
   {"console": "xr_weapons"}, {"wait": 2}, {"until": "regex", "timeout": 20},
   {"capture": "name"}, {"stats": "label"},
   {"swing": {"hand": "right", "from": [x, y, z, yaw, pitch, roll], "to": [...], "time": 0.2, "speed": 6}}]

"until" looks at what the game logged after the step began, or after the last console / keys step or a step
with "mark": true; "from_start": true looks at the whole log.

With --server PORT the level runs on a dedicated co-op server (same binary, flat) that the VR game
joins; {"server": "net_givekeys"} types a server console command and "until" with
"log": "server" waits on the server's log. --bots N adds N flat players (no input) who join after
the VR player; {"face_player": P, "distance": 640} puts the VR player that far from player P,
facing them (positions from xr_where); {"bot": N, "bot_console": "xr_goto x y ang"} runs a console
command in bot N's game.

Poses are metres in the LOCAL space (y up, -z forward) and degrees. Buttons are Hand fields of
monado_remote (a_click, b_click, thumbstick_click, trackpad_touch, trackpad_force, trigger_value,
squeeze_value, thumbstick=[x, y] ...); they stay set until changed. Prints a JSON result with
the capture paths; captures are <work>/<name>-left.ppm / -right.ppm.
"""
import argparse, json, math, os, re, shutil, subprocess, tempfile, time

WHERE = re.compile(r'VR where: player=(\d+) local=(\d) pos=(-?\d+),(-?\d+),(-?\d+) ang=(-?\d+)')
from pathlib import Path
from monado_remote import Remote, Quat, Vec2
from smoke_world import CONFIG
from smoke_multiplayer import X11


def quat(yaw=0.0, pitch=0.0, roll=0.0):
    """Yaw about +Y (positive turns left), then pitch about +X (positive up), then roll about -Z."""
    y, p, r = (math.radians(a) / 2 for a in (yaw, pitch, roll))
    qy = (0.0, math.sin(y), 0.0, math.cos(y))
    qp = (math.sin(p), 0.0, 0.0, math.cos(p))
    qr = (0.0, 0.0, math.sin(r), math.cos(r))

    def mul(a, b):
        ax, ay, az, aw = a; bx, by, bz, bw = b
        return (aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
                aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz)
    x, yy, z, w = mul(mul(qy, qp), qr)
    return Quat(x, yy, z, w)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', required=True, type=Path)
    parser.add_argument('--grp', type=Path, help='the GRP (required unless --game)')
    parser.add_argument('--work-dir', required=True, type=Path)
    parser.add_argument('--script', required=True, type=Path)
    parser.add_argument('--display', default=':105')
    parser.add_argument('--remote-port', type=int, default=49777)
    parser.add_argument('--timeout', default=560, type=int)
    parser.add_argument('--map', default='', help='user map instead of E1L1')
    parser.add_argument('--level', default='1,1', help='episode,level when no --map is given (default E1L1); title: the title menu')
    parser.add_argument('--env', action='append', default=[], help='extra KEY=VALUE for the game')
    parser.add_argument('--args', default='', help='extra EDuke32 arguments (space separated)')
    parser.add_argument('--server', type=int, default=0, help='play on a dedicated co-op server on this port')
    parser.add_argument('--server-binary', type=Path, help='with --server: run the server from this binary (e.g. an older release)')
    parser.add_argument('--bots', type=int, default=0, help='with --server: flat players who join after the VR player')
    parser.add_argument('--pack', default='original-lowres', help='model pack (launcher --pack); "default": the game\'s own choice')
    parser.add_argument('--assets', type=Path, help='duke-vr-assets folder for the launcher (e.g. a scratch one with a test pack)')
    parser.add_argument('--cvar', action='append', default=[], help='NAME=VALUE written to the lab settings.cfg (e.g. r_precache=0)')
    parser.add_argument('--game', type=Path, help='a total conversion install folder (launcher --game; --grp is then only passed on '
                        'for a conversion that runs on Duke\'s GRP, Serious Sam TC)')
    parser.add_argument('--game-link', type=Path, help='like --game, but plays from a writable folder inside the lab: '
                        'symlinks to every entry of this install, real copies of its .cfg files (the install stays untouched)')
    parser.add_argument('--aa', type=Path, help='an Alien Armageddon 5.66 install folder (launcher --aa)')
    parser.add_argument('--copy', action='append', default=[], type=Path, help='file copied into the lab directory (e.g. a save game)')
    parser.add_argument('--vrpack', action='append', default=[], type=Path,
                        help='a model set zip copied into the lab\'s vrpacks (e.g. a prebuilt voxel-fury.zip; then --pack voxel-fury)')
    parser.add_argument('--fury-build', action='store_true', help='Ion Fury: let the launcher build its weapon models from fury.grp '
                        '(build_fury_pack.py, a few minutes of the run), as on a first launch')
    args = parser.parse_args()
    steps = json.loads(args.script.read_text())
    args.work_dir.mkdir(parents=True, exist_ok=True)
    lab = Path(tempfile.mkdtemp(prefix='scene-', dir=args.work_dir.resolve()))
    (lab / 'eduke32.cfg').write_text(CONFIG)
    if args.cvar:
        (lab / 'settings.cfg').write_text(''.join(f'{kv.split("=", 1)[0]} "{kv.split("=", 1)[1]}"\n' for kv in args.cvar))
    if args.game_link:
        # Games that write next to their data (saves, cfg, DATA/) get a private writable folder.
        args.game = lab / 'game'; args.game.mkdir()
        for entry in sorted(args.game_link.resolve().iterdir()):
            if entry.is_file() and entry.suffix.lower() in ('.cfg', '.ini'):
                (args.game / entry.name).write_bytes(entry.read_bytes())
            elif entry.is_dir() and entry.name in ('DATA', 'savegames'):
                shutil.copytree(entry.resolve(), args.game / entry.name)   # folders the game writes into
            else:
                (args.game / entry.name).symlink_to(entry)
    for source in args.copy:
        (lab / source.name).write_bytes(source.read_bytes())
    if not args.game:
        (lab / 'DUKE3D.GRP').symlink_to(args.grp.resolve())
    capture, console = lab / 'capture-request', lab / 'console-request'
    env = dict(os.environ, DISPLAY=args.display, SDL_VIDEODRIVER='x11', SDL_AUDIODRIVER='dummy',
               EDUKE32_XR='play', EDUKE32_XR_TEST_HELD='1',
               EDUKE32_XR_CAPTURE_REQUEST=str(capture), EDUKE32_XR_CONSOLE_REQUEST=str(console),
               XDG_DATA_HOME=str(lab / 'data'))
    env.update(kv.split('=', 1) for kv in args.env)
    launcher = Path(__file__).resolve().parents[2] / 'package/vr/eduke32-vr-play'
    if args.map and Path(args.map).is_file():
        # EDuke32 resolves user maps against its search path: copy into the lab directory.
        (lab / Path(args.map).name).write_bytes(Path(args.map).read_bytes())
        args.map = Path(args.map).name
    # --level title: start at the title menu (single player).
    level = ['-map', args.map] if args.map else [] if args.level == 'title' else ['-v' + args.level.split(',')[0], '-l' + args.level.split(',')[1]]
    pack = [] if args.pack == 'default' else ['--pack', args.pack]
    server, bots, flat = None, [], None
    # A total conversion's server and bots load it the way the launcher does: -j FOLDER -gamegrp NAME.
    tc = []
    if args.game:
        grps = [n for n in ('fury.grp', 'WGR2.grp', 'AMCSQUAD.GRP', 'awol.grp') if (args.game / n).exists()]
        tc = ['-j', str(args.game.resolve())] + (['-gamegrp', grps[0]] if grps else [])
        if (args.game / 'DATA/SS3DCONS/SS3DVARS.CON').is_file():
            tc += ['-j', str(args.game.resolve() / 'DATA'), '-h', 'ss3ddefs.def']
            if args.grp:
                # Keep loose files from the base install out of the TC search path.
                base = lab / 'tc-base'
                base.mkdir()
                (base / 'DUKE3D.GRP').symlink_to(args.grp.resolve())
                tc += ['-j', str(base), '-gamegrp', 'DUKE3D.GRP']
    # Model sets put where the launcher's own builds go (e.g. a prebuilt voxel-fury.zip).
    for source in args.vrpack:
        (lab / 'data/eduke32-vr/vrpacks').mkdir(parents=True, exist_ok=True)
        (lab / 'data/eduke32-vr/vrpacks' / source.name).write_bytes(source.read_bytes())
    if args.server:
        # Dedicated co-op server, flat, in its own directory; the VR game joins it.
        host = lab / 'server'; host.mkdir()
        (host / 'eduke32.cfg').write_text(CONFIG)
        if args.game and (args.game / 'DATA/SS3DCONS/SS3DVARS.CON').is_file():
            (host / 'settings.cfg').write_text('mus_enabled 0\nsnd_enabled 0\n')
        if not args.game:
            (host / 'DUKE3D.GRP').symlink_to(args.grp.resolve())
        if args.map and (lab / args.map).is_file():
            (host / args.map).write_bytes((lab / args.map).read_bytes())
        flat = {k: v for k, v in env.items() if not k.startswith('XR_') and k not in
                ('EDUKE32_XR', 'EDUKE32_XR_CAPTURE_REQUEST', 'EDUKE32_XR_CONSOLE_REQUEST', 'EDUKE32_XR_TEST_HELD')}
        server_log = (host / 'game.log').open('w')
        server = subprocess.Popen([str((args.server_binary or args.binary).resolve()), '-usecwd', '-nosetup', '-noautoload', '-nologo', '-dedicated',
                                   '-port', str(args.server), '-c2', *tc, *level, '-s1', *args.args.split()],
                                  cwd=host, env=flat, stdin=subprocess.PIPE, stdout=server_log, stderr=subprocess.STDOUT)
        server_text = lambda: (host / 'game.log').read_text(errors='replace')
        limit = time.monotonic() + 60
        while 'Multiplayer server initialized.' not in server_text() and time.monotonic() < limit and server.poll() is None:
            time.sleep(.2)
        time.sleep(3)
        level = ['-connect', f'127.0.0.1:{args.server}']
    assets = ['--assets', str(args.assets.resolve())] if args.assets else []
    if args.game:
        assets += ['--game', str(args.game.resolve())]
        # A total conversion on Duke's own GRP (Serious Sam TC) without one in its folder: --grp is passed on.
        if args.grp:
            assets += ['--grp', str(args.grp.resolve())]
    if args.aa:
        assets += ['--aa', str(args.aa.resolve())]
    command = [str(launcher), '--no-voxel-build', *(['--fury-build'] if args.fury_build else []), '--binary', str(args.binary.resolve()), *pack, *assets, '--',
               '-usecwd', '-noautoload', '-nologo', *level, *([] if args.server else ['-s1']), *args.args.split()]
    log_path = lab / 'game.log'
    text = lambda: log_path.read_text(errors='replace')
    deadline = time.monotonic() + args.timeout
    result = {'passed': False, 'captures': [], 'evidence_directory': str(lab)}
    remote = None

    def wait(predicate, seconds=60):
        limit = min(deadline, time.monotonic() + seconds)
        while not predicate():
            if process.poll() is not None:
                raise RuntimeError('game exited')
            if time.monotonic() > limit:
                return False
            time.sleep(.05)
        return True

    x11 = X11(args.display)

    def game_pids():
        # The launcher runs the game as a child (it relaunches it to switch model sets).
        pids, found = {process.pid}, True
        while found:
            found = False
            for entry in Path('/proc').iterdir():
                try:
                    if entry.name.isdigit() and int(entry.name) not in pids and \
                            int((entry / 'stat').read_text().rsplit(') ', 1)[1].split()[1]) in pids:
                        pids.add(int(entry.name)); found = True
                except (OSError, ValueError, IndexError):
                    pass
        return pids

    def game_window():
        for pid in game_pids():
            window, _ = x11.owned_window(pid)
            if window:
                return window
        return None

    with log_path.open('w') as log:
        process = subprocess.Popen(command, cwd=lab, env=env, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT)
        try:
            started = 'OpenXR menu presentation: 60 frames' if args.level == 'title' and not args.map else 'OpenXR world oracle: 60 frames'
            if not wait(lambda: started in text(), 300):
                raise RuntimeError('world did not start')
            for n in range(args.bots if args.server else 0):
                # Flat players: the plain binary in its own directory (no launcher, no input).
                bot = lab / f'bot{n}'; bot.mkdir()
                (bot / 'eduke32.cfg').write_text(CONFIG + f'\n[Comm Setup]\nPlayerName = "Bot{n}"\n')
                if not args.game:
                    (bot / 'DUKE3D.GRP').symlink_to(args.grp.resolve())
                if args.map and (lab / args.map).is_file():
                    (bot / args.map).write_bytes((lab / args.map).read_bytes())
                bots.append(subprocess.Popen([str(args.binary.resolve()), '-usecwd', '-nosetup', '-noautoload', '-nologo', '-ns', '-nm', *tc,
                                              '-connect', f'127.0.0.1:{args.server}', *args.args.split()],
                                             cwd=bot, env=dict(flat, EDUKE32_XR_CONSOLE_REQUEST=str(bot / 'console-request')), stdin=subprocess.DEVNULL, stdout=(bot / 'game.log').open('w'),
                                             stderr=subprocess.STDOUT))
                limit = time.monotonic() + 90
                while 'Multiplayer client level synchronization complete.' not in (bot / 'game.log').read_text(errors='replace') \
                        and time.monotonic() < limit and bots[-1].poll() is None:
                    time.sleep(.2)
            remote = Remote(args.remote_port).__enter__()
            packet = remote.packet
            for side in ('left', 'right'):
                hand = getattr(packet, side)
                hand.pose.position.x, hand.pose.position.y, hand.pose.position.z = (-.2 if side == 'left' else .2), 1.3, -.35
                hand.pose.orientation = quat()
            remote.send()
            time.sleep(4)
            console_mark = server_mark = None
            for step in steps:
                if 'pose' in step:
                    for name, value in step['pose'].items():
                        target = packet.head.center if name == 'head' else getattr(packet, name).pose
                        target.position.x, target.position.y, target.position.z = value[:3]
                        target.orientation = quat(*value[3:6])
                    remote.send()
                if 'swing' in step:
                    # {"swing": {"hand": "right", "from": [x,y,z,yaw,pitch,roll], "to": [...], "time": 0.2,
                    #  "speed": 6.0}}: moves the controller from one pose to the other in `time` seconds
                    # (100 updates a second) while it reports a linear velocity along the move: `speed` m/s
                    # (default: distance / time). The velocity goes back to zero at the end. "release": true lets
                    # go of the trigger at the end while still moving (a throw), "hold" seconds before stopping.
                    sw = step['swing']
                    hand = getattr(packet, sw.get('hand', 'right'))
                    start, end = sw['from'], sw['to']
                    duration = float(sw.get('time', .2))
                    delta = [end[i] - start[i] for i in range(3)]
                    length = math.sqrt(sum(d * d for d in delta)) or 1.0
                    speed = float(sw.get('speed', length / duration))
                    hand.linear_velocity.x, hand.linear_velocity.y, hand.linear_velocity.z = (d / length * speed for d in delta)
                    count = max(2, int(duration / .01))
                    for i in range(count + 1):
                        t = i / count
                        value = [start[k] + (end[k] - start[k]) * t for k in range(6)]
                        hand.pose.position.x, hand.pose.position.y, hand.pose.position.z = value[:3]
                        hand.pose.orientation = quat(*value[3:6])
                        remote.send()
                        time.sleep(duration / count)
                    if sw.get('release'):
                        # A throw: let go of the trigger at the end of the swing, still moving, and keep the
                        # velocity for `hold` seconds so a slow lab frame samples it.
                        hand.trigger_value, hand.trigger_click = 0.0, False
                        remote.send()
                        time.sleep(float(sw.get('hold', .6)))
                    hand.linear_velocity.x = hand.linear_velocity.y = hand.linear_velocity.z = 0.0
                    remote.send()
                if step.get('mark'):
                    # {"buttons": ..., "mark": true}: a following 'until' also sees what this step logged at once
                    # (a weapon switch can log its line before the next step starts).
                    console_mark = len(text())
                if 'buttons' in step:
                    for side, fields in step['buttons'].items():
                        hand = getattr(packet, side)
                        for field, value in fields.items():
                            if field in ('thumbstick', 'trackpad'):
                                setattr(hand, field, Vec2(*value))
                            elif field in ('linear_velocity', 'angular_velocity'):
                                vector = getattr(hand, field)
                                vector.x, vector.y, vector.z = value
                            else:
                                setattr(hand, field, type(getattr(hand, field))(value))
                        # The remote is a Valve Index: a real squeeze moves the grip's force sensor
                        # with its curl, and grip follows the force (a resting hand is curl alone).
                        if 'squeeze_value' in fields and 'squeeze_force' not in fields:
                            hand.squeeze_force = float(fields['squeeze_value'])
                    remote.send()
                if 'keys' in step:
                    # A following 'until' also sees what the keys logged at once.
                    console_mark = len(text())
                    # Keyboard input to the game's own window (menus), never the desktop.
                    window = game_window()
                    if not window:
                        raise RuntimeError('no game window for key input')
                    for key in step['keys']:
                        try:
                            # "hold": seconds each key stays down (default 0.08; a slow lab frame can take
                            # a quick tap's press and release together, so the game never sees it)
                            x11.press(window, key, float(step.get('hold', .08)), True)
                        except RuntimeError:
                            # The window went away under the key (e.g. the game quit to relaunch).
                            break
                        time.sleep(.35)
                if 'close' in step:
                    # The window manager's close (the window's X button): WM_DELETE_WINDOW to the
                    # game's window; the scene ends with how the game exited.
                    from Xlib import X, display as xdisplay, protocol
                    # Every top-level window that takes the close (the game's SDL window among them).
                    d = xdisplay.Display(args.display)
                    proto, delete = d.intern_atom('WM_PROTOCOLS'), d.intern_atom('WM_DELETE_WINDOW')
                    sent = 0
                    for target in d.screen().root.query_tree().children:
                        try:
                            if delete in (target.get_wm_protocols() or []):
                                target.send_event(protocol.event.ClientMessage(window=target, client_type=proto,
                                                                               data=(32, [delete, X.CurrentTime, 0, 0, 0])))
                                sent += 1
                        except Exception:
                            pass
                    d.flush(); d.close(); closed_at = time.monotonic()
                    if not sent:
                        raise RuntimeError('no window to close')
                    try:
                        process.wait(step.get('timeout', 20))
                        result['closed'] = {'seconds': round(time.monotonic() - closed_at, 1), 'exit': process.returncode,
                                            'crashed': 'Caught signal' in text()}
                    except subprocess.TimeoutExpired:
                        result['closed'] = {'seconds': None, 'exit': None}
                    break
                if 'console' in step:
                    # A following 'until' also sees what the command logged at once.
                    console_mark = len(text())
                    console.write_text(step['console'] + '\n'); wait(lambda: not console.exists(), 30)
                if 'wait' in step:
                    end = time.monotonic() + step['wait']
                    while time.monotonic() < end:
                        if process.poll() is not None:
                            raise RuntimeError('game exited')
                        remote.send(); time.sleep(.05)
                if 'face_player' in step:
                    mark = len(text())
                    console.write_text('xr_where\n'); wait(lambda: not console.exists(), 30)
                    wait(lambda: len(WHERE.findall(text()[mark:])) >= 2
                         and any(int(m[0]) == int(step['face_player']) for m in WHERE.findall(text()[mark:])), 30)
                    rows = {int(m[0]): m for m in WHERE.findall(text()[mark:])}
                    target = rows.get(int(step['face_player']))
                    if target is None:
                        raise RuntimeError(f'no player {step["face_player"]} in xr_where')
                    x, y, ang = int(target[2]), int(target[3]), int(target[5])
                    distance = step.get('distance', 640)
                    # In front of them, facing them.
                    gx = int(x + distance * math.cos(ang * math.pi / 1024)); gy = int(y + distance * math.sin(ang * math.pi / 1024))
                    # "turn": Build angle added to facing them (1024: their back to the player, looking away from them).
                    turn = int(step.get('turn', 0))
                    console.write_text(f'xr_goto {gx} {gy} {(ang + 1024 + turn) & 2047}\n'); wait(lambda: not console.exists(), 30)
                if 'bot' in step:
                    # {"bot": N, "console": "xr_goto x y ang"}: a console command in bot N's game.
                    request = lab / f'bot{step["bot"]}' / 'console-request'
                    bot_log = request.parent / 'game.log'
                    bot_mark = len(bot_log.read_text(errors='replace'))
                    request.write_text(step['bot_console'] + '\n'); wait(lambda: not request.exists(), 30)
                    if 'bot_until' in step:
                        ok = wait(lambda: re.search(step['bot_until'], bot_log.read_text(errors='replace')[bot_mark:]) is not None,
                                  step.get('timeout', 20))
                        result.setdefault('until', []).append({'bot: ' + step['bot_until']: ok})
                if 'server' in step:
                    server_mark = len(server_text())
                    server.stdin.write((step['server'] + '\n').encode()); server.stdin.flush()
                if 'until' in step and step.get('log') == 'server':
                    start = 0 if step.get('from_start') else (server_mark or 0)
                    ok = wait(lambda: re.search(step['until'], server_text()[start:]) is not None, step.get('timeout', 20))
                    result.setdefault('until', []).append({'server: ' + step['until']: ok})
                elif 'until' in step:
                    start = 0 if step.get('from_start') else min(len(text()), console_mark if console_mark is not None else len(text()))
                    console_mark = None
                    ok = wait(lambda: re.search(step['until'], text()[start:]) is not None, step.get('timeout', 20))
                    result.setdefault('until', []).append({step['until']: ok})
                if 'stats' in step:
                    # {"stats": "label"}: open files, threads and memory of the game process(es).
                    row = {'label': step['stats'], 'fds': 0, 'threads': 0, 'rss_kb': 0}
                    for pid in game_pids():
                        try:
                            row['fds'] += len(os.listdir(f'/proc/{pid}/fd'))
                            status = Path(f'/proc/{pid}/status').read_text()
                            row['threads'] += int(re.search(r'Threads:\s+(\d+)', status)[1])
                            row['rss_kb'] += int(re.search(r'VmRSS:\s+(\d+)', status)[1])
                        except (OSError, TypeError):
                            pass
                    result.setdefault('stats', []).append(row)
                if 'capture' in step:
                    stem = lab / step['capture']
                    capture.write_text(str(stem) + '\n'); wait(lambda: not capture.exists(), 60)
                    # Both eyes written completely (sizes stop changing).
                    eyes = [Path(f'{stem}-{e}.ppm') for e in ('left', 'right')]
                    sizes = None
                    for _ in range(100):
                        now = [e.stat().st_size if e.is_file() else -1 for e in eyes]
                        if now == sizes and min(now) > 0:
                            break
                        sizes = now; time.sleep(.2)
                    result['captures'].append(str(stem) + '-left.ppm')
            result['alive'] = (process.poll() is None or result.get('closed', {}).get('exit') == 0) and 'OpenXR world stopped' not in text()
            result['passed'] = result['alive'] and all(v for u in result.get('until', []) for v in u.values())
        except RuntimeError as error:
            result['error'] = str(error)
        finally:
            if remote:
                remote.close()
            for bot in bots:
                if bot.poll() is None:
                    bot.terminate()
                    try:
                        bot.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        bot.kill(); bot.wait()
            if server and server.poll() is None:
                server.terminate()
                try:
                    server.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    server.kill(); server.wait()
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill(); process.wait()
    print(json.dumps(result, indent=2))
    return 0 if result['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
