"""Plays Diablo II: Resurrected behind the other windows, by name and in silence. docs/background/driving.md.

  run.py start [--saves FOLDER] [--with-pid PID] [--desktop shared]   starts the game; FOLDER holds characters to copy in
  run.py send "do jump-exit-nearest" settle        sends commands in turn and prints what the mod said to each
  run.py warm [N] [--build FOLDER]                 sees to it that N games of the pool are loaded with a build, 2 if not
                                                   given, so that the next check begins at once
  run.py status                                    whether a run is under way, in the owner's installation or a test copy
  run.py stop                                      ends the run that "start" began and the checks of this worktree, and puts
                                                   everything back; the pool's other games and checks go on
  run.py stop --all                                ends every game and check there is, also those of others
  run.py check SCRIPT_OR_FOLDER ...                plays check scripts in the run that "start" began
  run.py check SCRIPT_OR_FOLDER ... --saves        plays them in the pool of test copies, in as many games at once as it is
                                                   given, and waits its turn; the owner's installation is left alone
  run.py check SCRIPT_OR_FOLDER ... --saves --alone   the same while nobody else plays, in one game, to measure times
  run.py restore                                   the same as stop, after a guard that was itself ended
"""
import argparse
import contextlib
import functools
from pathlib import Path
import subprocess
import sys
import threading
import time

import audio
import client
import desktop
import guard
import lock
import log_tail
import own_desktop
import session as run
import warm

HERE = Path(__file__).resolve().parent
LOOK_SECONDS = 0.2


def copy_home(home, copy):
    """Where the run in this test copy is written down."""
    return Path(home) / f'copy-{copy}'


def homes(home):
    """(what to call it, folder) of the run in the owner's installation and of each test copy's."""
    numbers = sorted(int(folder.name[5:]) for folder in Path(home).glob('copy-*') if folder.name[5:].isdigit())
    return [('', Path(home))] + [(f'Copy {number}', copy_home(home, number)) for number in numbers]


def launch_guard(home, characters, own=None):
    """The guard outlives this process and the console, terminal or assistant that it runs in. On the
    desktop `own`, if that is given, and with it all it starts."""
    pythonw = Path(sys.executable).with_name('pythonw.exe')
    command = [str(pythonw if pythonw.exists() else sys.executable), '-B', str(HERE / 'guard.py'), str(home)] + ([str(characters)] if characters else [])
    apart = subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP
    quiet = {'stdin': subprocess.DEVNULL, 'stdout': subprocess.DEVNULL, 'stderr': subprocess.DEVNULL, 'close_fds': True, 'cwd': str(home)}

    def launch(flags):
        return own.launch(command, home, flags) if own else subprocess.Popen(command, creationflags=flags, **quiet)
    try:
        return launch(apart | subprocess.CREATE_BREAKAWAY_FROM_JOB)
    except OSError:
        print('Warning: Windows ties the guard to this terminal. Close the terminal only after "run.py stop".')
        return launch(apart)


def said_by_guard(home):
    log = Path(home) / 'guard.log'
    return log.read_text(encoding='utf-8').splitlines() if log.exists() else []


def owners_end(home):
    """Raises GameRunning if the guard here ended its game for the owner's, with which process that was taken for."""
    for line in said_by_guard(home):
        if warm.OWNER_PLAYS in line:
            raise run.GameRunning(line[line.index(warm.OWNER_PLAYS):])


def start(session, home, characters=None, out=print, wait=True):
    """Until the mod listens, or without `wait` only until the guard is at work. Refused if the run is over before that,
    and GameRunning if the owner's game ended it. Tells first that the game is about to start, for whoever works at the computer."""
    home = Path(home)
    if guard.alive(home):
        raise run.Refused('a run is under way; "run.py stop" ends it')
    if run.load(home):
        raise run.Refused('an earlier run was not put back; "run.py restore" does it')
    if characters and not Path(characters).is_dir():
        raise run.Refused(f'there is no folder {characters}')
    everything = desktop.processes()
    run.check(session, desktop.programs(session.names, everything), everything)
    home.mkdir(parents=True, exist_ok=True)
    for old in ('stop', 'seen.json', 'guard.log', warm.REST, warm.AT_REST):
        (home / old).unlink(missing_ok=True)
    where = 'on a desktop of its own' if session.desktop else 'behind the other windows'
    out(f'Starting Diablo II: Resurrected now, {where}.')
    sys.stdout.flush()
    # Held until the guard is on it, for a desktop goes with its last handle or program.
    with own_desktop.Desktop(session.desktop) if session.desktop else contextlib.nullcontext() as own:
        run.save(session, home)
        process = launch_guard(home, characters, own)
        while process.poll() is None and not guard.alive(home):
            time.sleep(LOOK_SECONDS)
        if wait or process.poll() is not None:
            wait_for_mod(home, lambda: process.poll() is None)


def wait_for_mod(home, running):
    """Until the mod listens, for as long as `running` says that the run goes on. GameRunning if the owner's game ended
    it, Refused for any other end."""
    home = Path(home)
    while running():
        now = run.load(home)
        if now and now.pids and (home / 'seen.json').exists():
            try:
                client.Client(now, home).close()
                return
            except client.NotThere:
                pass
        time.sleep(LOOK_SECONDS)
    owners_end(home)
    raise run.Refused('the game did not get as far as listening. The guard says:\n' + '\n'.join(said_by_guard(home)))


def send(home, commands, everything=False, out=print, loader=False):
    """Prints for each command its name, what the mod said to it, and the answer. Whether all were done.

    All that stands between two names is of the first, also what came after its answer. What came after the last send
    is printed first by the next one, so that no line of the log is lost or printed twice. With `loader`, what the loader's
    own log got meanwhile is printed too, after a bar: it comes from another thread, so its place is only about right.
    """
    session, good = run.load(home), True
    if not session or not guard.alive(home):
        raise run.Refused('no run is under way')
    loaders = log_tail.Added(session.loader_log) if loader else None
    with client.patient(session, home, lambda: guard.alive(home), lambda text: print(text, file=sys.stderr, flush=True)) as connection:
        def show(lines):
            for line in lines:
                if everything or client.worth_reading(line):
                    out(line)
            for line in loaders.lines() if loaders else []:
                out(f'| {line}')

        try:
            for place, command in enumerate(commands):
                before = connection.last
                earlier, lines, answer = connection.do(command)
                if not place and any(everything or client.worth_reading(line) for line in earlier):
                    out(f'> still of {before}' if before else '> from the start')
                show(earlier)
                out(f'> {client.shown(command)}')
                show(lines)
                out(f'= {answer}')
                connection.printed()
                good = good and not answer.startswith(('error', 'refused', 'not taken'))
        finally:  # also when the game has gone: then these are its last words
            show(connection.unread())
            connection.printed()
    return good


def stop(home, out=print):
    home = Path(home)
    if not guard.alive(home):
        raise run.Refused('no run is under way' + ('; "run.py restore" puts back what one left' if run.load(home) else ''))
    (home / 'stop').write_text('')
    while guard.alive(home):  # it ends the game by itself if that doesn't end
        time.sleep(LOOK_SECONDS)
    out('\n'.join(said_by_guard(home)))


def stop_checks(home, caller=None, out=print):
    """Ends the checks of this caller and the run in the owner's installation, or without a caller every check and run."""
    import pool  # here, for it imports this module
    home, stopped, share, asked = Path(home), {}, pool.Pool(home), None
    while home.is_dir():
        there = share.stop(caller, asked if caller else None)
        asked = set(there) if asked is None else asked  # one that comes later wasn't meant
        copies = {copy for name, held in there.items() if name in asked for copy in held}
        alive = [(name, each) for name, each in homes(home) if guard.alive(each)]
        ours = [(name, each) for name, each in alive if caller is None or not name or int(name.split()[1]) in copies]
        if not asked & set(there) and not ours:
            break
        for name, each in ours:
            stopped[name] = each
            if caller is None or not name:
                (each / 'stop').write_text('')
        time.sleep(LOOK_SECONDS)
    found = bool(asked or stopped)
    # Not those that are ending, as the ones do that the last check to leave told to.
    others = len([name for name, each in homes(home) if name and guard.alive(each) and not (each / 'stop').exists()])
    if not found:
        raise run.Refused('no run is under way' + (f' from here; the pool has {others} games loaded, which "run.py stop --all" ends' if others else '')
                          + ('; "run.py restore" puts back what one left' if any(run.load(each) and not guard.alive(each) for _, each in homes(home)) else ''))
    for name, each in stopped.items():
        out('\n'.join([f'{name}:'] * bool(name) + said_by_guard(each)))
    if others:
        out(f'The pool still has {others} games loaded, which "run.py stop --all" ends.')


def status(home, out=print):
    import pool
    for line in pool.Pool(home).about() if Path(home).is_dir() else ():
        out(line)
    alive, left, kept = [], [], warm.standing(home)
    for name, each in homes(home):
        if name and (copy := int(name.split()[1])) in kept:
            out(warm.about(name, each, kept[copy]))
            continue
        under_way = guard.alive(each)
        owed = not under_way and run.load(each) is not None
        alive += [name or "the owner's installation"] * under_way
        left += [name or "the owner's installation"] * owed
        if not name or under_way or owed:
            out('\n'.join([f'{name}:'] * bool(name) + said_by_guard(each)))
    if alive:
        out(f'A run is under way: {", ".join(alive)}.')
    if left:
        out(f'An earlier run was not put back: {", ".join(left)}.')
    if not alive and not left:
        out('No other run.' if kept else 'No run.')


def restore_all(home):
    """Whatever guards that were ended have left, each in a thread of its own: a thread joins the run's desktop, and only
    one."""
    owed = [(name, each) for name, each in homes(home) if run.load(each) and not guard.alive(each)]
    if not owed:
        restore(home)  # which says why there is nothing to do
        return
    trouble = []

    def one(name, each):
        try:
            if name:
                print(f'{name}:')
            restore(each)
        except Exception as problem:  # the others are put back all the same
            trouble.append(f'{name}: {problem}' if name else str(problem))
    for each in owed:
        thread = threading.Thread(target=one, args=each)
        thread.start()
        thread.join()
    if trouble:
        raise run.Refused('\n'.join(trouble))


def restore(home):
    home = Path(home)
    session, say = run.load(home), guard.Say(home)
    if guard.alive(home):
        raise run.Refused('the guard is at work; "run.py stop" makes it put everything back')
    if not session:
        print('There is nothing to put back.')
        return
    ours = lock.Lock(home, guard.LOCK)
    ours.take()
    try:
        put_back(session, home, say)
    finally:
        ours.close()
    print('\n'.join(said_by_guard(home)))


def put_back(session, home, say):
    """What a guard that was ended has left. Only with the guard's lock, and in a thread that has no window yet."""
    if session.desktop:  # its windows can only be asked from there; if it is gone, so are they
        own_desktop.join(session.desktop)
    mute, own = audio.Mute(), guard.Guard(session, home, say)
    if session.made or not session.ended:
        own.silence(own.pids())  # takes hold of the sound, to give it back when the game has gone
        own.close()
        if own.mute.held:
            own.unmute()
        run.undo(session, home, say)
    if session.muted:
        mute.silence(session.of_its_folder(desktop.programs(session.names)))
        if mute.held and mute.give_back() or session.copy:
            # Windows keeps a mute for a program by its path. That of a test copy is only ever a test's, and the next
            # one there takes hold of it and gives it back.
            session.muted = False
        else:
            session.ended = session.ended or 'the guard was ended'
            run.save(session, home)
            print('Windows still has the game muted. Start it in the usual way and run this again, or use the volume mixer.')
    own.finish()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--home', type=Path, default=run.HOME, help='where the run is written down')
    actions = parser.add_subparsers(dest='action', required=True)
    starting = actions.add_parser('start')
    starting.add_argument('--game', type=Path, default=run.GAME, help='the installation to start; the owner\'s if not given')
    starting.add_argument('--saves', help='a folder whose files are copied to the test\'s characters, or the name of a prepared character')
    checking = actions.add_parser('check')
    checking.add_argument('paths', nargs='+', type=Path, help='scripts, and folders of them')
    checking.add_argument('--saves', nargs='?', const='', help='start and end the game; a folder or prepared character instead of the one each script names')
    checking.add_argument('--build', help='a folder that build.ps1 -GameDir staged the mod into, or "installed" for the one in the owner\'s game; the newest staged one if not given')
    checking.add_argument('--copies', type=int, help='take no more games than this at once; the pool decides how many of them there are')
    checking.add_argument('--alone', action='store_true', help='with --saves, wait until nobody else plays, play in one game, and let nobody begin meanwhile: for measuring times')
    checking.add_argument('--game', type=Path, help='with --saves, play in this installation, one game at a time, and not in test copies')
    warming = actions.add_parser('warm')
    warming.add_argument('number', nargs='?', type=int, default=2, help='how many')
    warming.add_argument('--build', help='as for check')
    for each in (starting, checking, warming):
        each.add_argument('--characters', type=Path, default=run.CHARACTERS, help='where the prepared characters are')
    for each in (starting, checking):
        each.add_argument('--desktop', choices=('shared', 'own'), default='own', help='own: on a desktop nobody sees, where the game can\'t take the front and Alt+Tab doesn\'t lead')
    starting.add_argument('--debug-mode', action='store_true', help='start the loader with -debug_mode, which also loads the cheat settings saved in its config folder')
    starting.add_argument('--with-pid', type=int, default=0, help='end the run when this process ends')
    warming.add_argument('--with-pid', type=int, help='end them when this process ends; the assistant or terminal that this comes from if not given')
    checking.add_argument('--fresh', action='store_true', help='with --saves, a game of its own for every script')
    sending = actions.add_parser('send')
    sending.add_argument('commands', nargs='+', help='"-" reads them from the input, one on a line')
    sending.add_argument('--all', action='store_true', help='print every line of the mod\'s log, not only speech')
    sending.add_argument('--loader', action='store_true', help='print what the loader\'s own log gets too')
    stopping = actions.add_parser('stop')
    stopping.add_argument('--all', action='store_true', help='also the checks of others and the loaded games of the pool')
    for name in ('restore', 'status'):
        actions.add_parser(name)
    asked = parser.parse_args()
    try:
        if asked.action == 'start':
            saves = run.character_folder(asked.saves, asked.characters) if asked.saves else None
            session = run.Session(game=str(asked.game), until=asked.with_pid, desktop=run.desktop_name(asked.desktop))
            session.command += ['-debug_mode'] if asked.debug_mode else []
            import pool
            if others := len(pool.Pool(asked.home).askers()):
                raise run.Refused(f'{others} check{"s" * (others != 1)} under way, whose games this would end; "run.py status" tells of them')
            start(session, asked.home, saves)
            print('The game runs in the background and the mod listens.')
        elif asked.action == 'check':
            import lanes  # here, for it imports this module
            out, note = (functools.partial(print, file=where, flush=True) for where in (sys.stdout, sys.stderr))
            if asked.saves is None:
                return 0 if lanes.play_here(asked.paths, asked.home, out, note) else 1
            return 0 if lanes.play_in_copies(asked.paths, asked.home, saves=asked.saves, characters=asked.characters, game=asked.game, build=asked.build,
                                             most=asked.copies, alone=asked.alone, out=out, note=note, desktop_kind=asked.desktop, fresh=asked.fresh) else 1
        elif asked.action == 'warm':
            import lanes
            lanes.warm_up(asked.number, asked.home, build=asked.build, until=asked.with_pid, characters=asked.characters)
        elif asked.action == 'send':
            commands = sys.stdin.read().splitlines() if asked.commands == ['-'] else asked.commands
            return 0 if send(asked.home, [line.strip() for line in commands if line.strip()], asked.all, loader=asked.loader) else 1
        elif asked.action == 'status':
            status(asked.home)
        elif asked.action == 'stop':
            import lanes
            stop_checks(asked.home, None if asked.all else str(lanes.CALLER))
        else:
            restore_all(asked.home)
    except (run.Refused, client.NotThere, ConnectionError, RuntimeError, ValueError) as problem:
        print(problem, file=sys.stderr)
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
