"""Plays Diablo II: Resurrected behind the other windows, by name and in silence. docs/testing.md, "In the background".

  run.py start [--saves FOLDER] [--with-pid PID] [--desktop shared]   starts the game; FOLDER holds characters to copy in
  run.py send "do jump-exit-nearest" settle        sends commands in turn and prints what the mod said to each
  run.py status                                    whether a run is under way
  run.py stop                                      ends the game and puts everything back
  run.py check SCRIPT_OR_FOLDER [--saves [NAME]]   plays check scripts; with --saves in games it starts and ends,
                                                   one for all of them unless --fresh
  run.py restore                                   the same after a guard that was itself ended
"""
import argparse
import contextlib
from pathlib import Path
import subprocess
import sys
import time

import audio
import client
import desktop
import guard
import log_tail
import own_desktop
import session as run

HERE = Path(__file__).resolve().parent
LOOK_SECONDS = 0.2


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


def start(session, home, characters=None, out=print):
    """Until the mod listens. Refused if the run is over before that. Tells first that the game is about to start, for
    whoever works at the computer."""
    home = Path(home)
    if guard.alive(home):
        raise run.Refused('a run is under way; "run.py stop" ends it')
    if run.load(home):
        raise run.Refused('an earlier run was not put back; "run.py restore" does it')
    if characters and not Path(characters).is_dir():
        raise run.Refused(f'there is no folder {characters}')
    run.check(session, desktop.named(session.names))
    home.mkdir(parents=True, exist_ok=True)
    for old in ('stop', 'seen.json', 'guard.log'):
        (home / old).unlink(missing_ok=True)
    where = 'on a desktop of its own' if session.desktop else 'behind the other windows'
    out(f'Starting Diablo II: Resurrected now, {where}.')
    sys.stdout.flush()
    # Held until the guard is on it, for a desktop goes with its last handle or program.
    with own_desktop.Desktop(session.desktop) if session.desktop else contextlib.nullcontext() as own:
        run.save(session, home)
        _wait_for_mod(session, home, launch_guard(home, characters, own))


def _wait_for_mod(session, home, process):
    while process.poll() is None:
        now = run.load(home)
        if now and now.pids and (home / 'seen.json').exists():
            try:
                client.Client(now, home).close()
                return
            except client.NotThere:
                pass
        time.sleep(LOOK_SECONDS)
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
    with client.Client(session, home) as connection:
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
                out(f'> {command}')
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


def restore(home):
    home = Path(home)
    session, say = run.load(home), guard.Say(home)
    if guard.alive(home):
        raise run.Refused('the guard is at work; "run.py stop" makes it put everything back')
    if not session:
        print('There is nothing to put back.')
        return
    lock = guard.Lock(home)
    lock.take()
    try:
        _restore(session, home, say)
    finally:
        lock.close()
    print('\n'.join(said_by_guard(home)))


def _restore(session, home, say):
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
        mute.silence(desktop.named(session.names))
        if mute.held and mute.give_back():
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
    starting.add_argument('--game', type=Path, default=run.GAME)
    starting.add_argument('--saves', help='a folder whose files are copied to the test\'s characters, or the name of a prepared character')
    checking = actions.add_parser('check')
    checking.add_argument('path', type=Path, help='a script, or a folder of them')
    checking.add_argument('--saves', nargs='?', const='', help='start and end the game; a folder or prepared character instead of the one each script names')
    checking.add_argument('--game', type=Path, default=run.GAME)
    for each in (starting, checking):
        each.add_argument('--desktop', choices=('shared', 'own'), default='own', help='own: on a desktop nobody sees, where the game can\'t take the front and Alt+Tab doesn\'t lead')
        each.add_argument('--characters', type=Path, default=run.CHARACTERS, help='where the prepared characters are')
    starting.add_argument('--debug-mode', action='store_true', help='start the loader with -debug_mode, which also loads the cheat settings saved in its config folder')
    starting.add_argument('--with-pid', type=int, default=0, help='end the run when this process ends')
    checking.add_argument('--fresh', action='store_true', help='with --saves, a game of its own for every script')
    sending = actions.add_parser('send')
    sending.add_argument('commands', nargs='+', help='"-" reads them from the input, one on a line')
    sending.add_argument('--all', action='store_true', help='print every line of the mod\'s log, not only speech')
    sending.add_argument('--loader', action='store_true', help='print what the loader\'s own log gets too')
    for name in ('stop', 'restore', 'status'):
        actions.add_parser(name)
    asked = parser.parse_args()
    try:
        if asked.action == 'start':
            saves = run.character_folder(asked.saves, asked.characters) if asked.saves else None
            session = run.Session(game=str(asked.game), until=asked.with_pid, desktop=run.desktop_name(asked.desktop))
            session.command += ['-debug_mode'] if asked.debug_mode else []
            start(session, asked.home, saves)
            print('The game runs in the background and the mod listens.')
        elif asked.action == 'check':
            import check  # here, for it imports this module
            note = lambda line: print(line, file=sys.stderr)
            return 0 if check.check(asked.path, asked.home, asked.saves, asked.characters, asked.game, note=note, desktop=asked.desktop, fresh=asked.fresh) else 1
        elif asked.action == 'send':
            commands = sys.stdin.read().splitlines() if asked.commands == ['-'] else asked.commands
            return 0 if send(asked.home, [line.strip() for line in commands if line.strip()], asked.all, loader=asked.loader) else 1
        elif asked.action == 'status':
            print('\n'.join(said_by_guard(asked.home)))
            print('A run is under way.' if guard.alive(asked.home) else 'An earlier run was not put back.' if run.load(asked.home) else 'No run.')
        else:
            {'stop': stop, 'restore': restore}[asked.action](asked.home)
    except (run.Refused, client.NotThere, ConnectionError, RuntimeError, ValueError) as problem:
        print(problem, file=sys.stderr)
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
