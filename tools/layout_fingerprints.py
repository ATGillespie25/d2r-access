"""Check, explain and re-derive the native layout fingerprints after a game or loader update.

The native readers guard their field offsets with a hash of complete game
functions (`src/layout_check.h`). A new D2RLoader build can break those without
the game changing at all, because the loader patches the game's code: usually it
just redirects a call into code it allocates at run time, occasionally it
rewrites an instruction or replaces a whole function with a thunk. Those
cases need different answers, and this tells them apart.

Every table of `{rva, size, hash}` in `src/` is read, wherever it stands and
whatever it is called. The exit code is 0 when all of them match the dump.

Inputs:
  - the live dump the plugin writes on first front end, under the NEW game and
    loader: <game>/d2rloader/plugins/d2r-access/D2R.text.bin (+ .json)
  - re/D2R.rebuilt.exe, the reconstructed live image from a known-good loader
    (file offset == RVA). Optional: without it, checks are only re-hashed.

Usage (from the repo root):
    python tools/layout_fingerprints.py --game "<game dir>"            # report
    python tools/layout_fingerprints.py --dump "<folder of the dump>"  # a dump kept elsewhere
    python tools/layout_fingerprints.py --game "<game dir>" --rewrite  # write the new hashes in place
--game may be left out when the D2R_GAME_DIR environment variable names the game folder.

What passes without the bytes being the same, and is counted in the report:
  our own hook     the plugin hooks the function, so the dump holds a jump at its
                   start. The bytes the hook checks (`...Prefix` in the source)
                   are put back before hashing.
  taken by loader  an entry marked `mayBeDetoured` that starts with a jump, or one
                   with a `loaderCallee` that is filled with int3.
  not code         an entry outside .text, which this dump does not hold.

Verdicts on what does not match:
  redirected-call  only the operand of a relative call/jump moved. The masked
                   hash already ignores it, so nothing needs doing.
  patched-code     the loader rewrote an instruction. Read it before re-deriving:
                   the change may alter a field the reader depends on (1.3.0-beta
                   widened ObjectData+8 from a byte to a word this way).
  detoured         the function now starts with a jump. If the reader only calls
                   it, mark the entry `mayBeDetoured` instead of re-hashing; its
                   body belongs to the loader and is not ours to fingerprint.
"""

import argparse
import json
import os
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parent.parent
VALUE = r"[A-Za-z_][\w:]*|0x[0-9A-Fa-f]+|\d+"
# {rva, size, 0x...ULL} and what may follow the hash: `true` (mayBeDetoured) or a loaderCallee.
ENTRY = re.compile(r"\{\s*(" + VALUE + r")\s*,\s*(" + VALUE + r")\s*,\s*0x([0-9A-Fa-f]{1,16})ULL\s*(?:,\s*([^{}]*?)\s*)?\}")
CONSTANT = re.compile(r"\b(\w+)\s*=\s*(0x[0-9A-Fa-f]+|\d+)\b")
HOOK = re.compile(r"InstallInlineHook\(\s*(" + VALUE + r")\s*,\s*(\w+)")
BYTES = re.compile(r"\b(\w+)\[\]\s*=\s*\{([^{}]*)\}")

FNV_BASIS, FNV_PRIME, MASK64 = 14695981039346656037, 1099511628211, (1 << 64) - 1
RELATIVE = (0xE8, 0xE9)
TRAP = 0xCC


def masked_hash(data):
    """FNV-1a with the operand of every relative call/jump hashed as zero.

    Must stay identical to LayoutCheck::Hash in src/layout_check.h.
    """
    value, at, size = FNV_BASIS, 0, len(data)
    while at < size:
        byte = data[at]
        value = ((value ^ byte) * FNV_PRIME) & MASK64
        if byte in RELATIVE:
            operand = min(4, size - at - 1)
            for _ in range(operand):
                value = (value * FNV_PRIME) & MASK64
            at += operand
        at += 1
    return value


def read_sources():
    """Every checked function and every hook of the source.

    Returns ({file: [(rva, size, hash, extra)]}, {rva: the bytes its hook checks}, [what could not be read]).
    """
    texts = {path.relative_to(REPO).as_posix(): path.read_text(encoding="utf-8")
             for path in sorted((REPO / "src").rglob("*")) if path.suffix in (".h", ".cpp")}
    local = {name: {key: int(value, 0) for key, value in CONSTANT.findall(text)} for name, text in texts.items()}
    everywhere = {}
    for constants in local.values():
        for key, value in constants.items():
            everywhere.setdefault(key, set()).add(value)

    def number(name, token):
        if token[0].isdigit():
            return int(token, 0)
        token = token.split("::")[-1]
        if token in local[name]:
            return local[name][token]
        known = everywhere.get(token, ())
        return next(iter(known)) if len(known) == 1 else None

    tables, hooks, unread = {}, {}, []
    for name, text in texts.items():
        entries = []
        for match in ENTRY.finditer(text):
            rva, size = number(name, match[1]), number(name, match[2])
            if rva is None or size is None:
                unread.append(f"{name}: {match[0]}")
                continue
            entries.append((rva, size, int(match[3], 16), match[4] or ""))
        if entries:
            tables[name] = entries
        arrays = {key: body for key, body in BYTES.findall(text)}
        for rva, prefix in HOOK.findall(text):
            at = number(name, rva)
            body = arrays.get(prefix)
            if at is None or body is None:
                if prefix != "uint32_t":  # the declaration, not a call
                    unread.append(f"{name}: hook of {rva} with {prefix}")
                continue
            hooks[at] = bytes(int(value, 0) for value in body.replace("\n", " ").split(",") if value.strip())
    return tables, hooks, unread


def load_images(folder):
    info_path, dump_path = folder / "D2R.text.json", folder / "D2R.text.bin"
    if not dump_path.exists():
        sys.exit(f"no live dump at {dump_path}\nLaunch the game once under the new loader first.")
    info = json.loads(info_path.read_text(encoding="utf-8"))
    reference_path = REPO / "re/D2R.rebuilt.exe"
    reference = reference_path.read_bytes() if reference_path.exists() else None
    return info, dump_path.read_bytes(), reference


def classify(live, reference, size):
    """Why two versions of the same function differ."""
    if live[:2] == b"\xff\x25" or live[:1] == b"\xe9":
        return "detoured"
    if reference is None:
        return "changed"
    for at in range(size):
        if live[at] == reference[at]:
            continue
        start = next((back for back in range(at - 1, max(-1, at - 5), -1)
                      if live[back] == reference[back] and live[back] in RELATIVE), None)
        if start is None:
            return "patched-code"
    return "redirected-call"


def taken_by_loader(live, extra):
    """What LayoutCheck::Verify lets pass although the bytes are the loader's."""
    if extra.endswith("true"):
        return live[:1] == b"\xe9" or live[:2] == b"\xff\x25"
    return bool(extra) and extra != "false" and all(byte == TRAP for byte in live)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    game_dir = os.environ.get("D2R_GAME_DIR")
    parser.add_argument("--game", default=game_dir, help="game folder; defaults to D2R_GAME_DIR")
    parser.add_argument("--dump", help="folder holding D2R.text.bin and D2R.text.json, instead of --game")
    parser.add_argument("--rewrite", action="store_true", help="write the re-derived hashes into the tables")
    args = parser.parse_args()
    if not args.dump and not args.game:
        parser.error("name the game folder with --game or the dump's own with --dump")

    folder = pathlib.Path(args.dump) if args.dump else pathlib.Path(args.game) / "d2rloader/plugins/d2r-access"
    info, dump, reference = load_images(folder)
    tables, hooks, unread = read_sources()
    text_rva = info["textRva"]
    print(f"live dump: game {info.get('build') or '?'}, loader {info.get('loader') or 'not recorded'}, .text RVA {text_rva:#x}, "
          f"{len(dump)} bytes, {info.get('unreadablePages')} unreadable page(s)")
    print(f"reference: {'re/D2R.rebuilt.exe' if reference is not None else 'absent - verdicts limited'}\n")

    same = hooked = loader = outside = 0
    stale = {}
    for name, checks in tables.items():
        wrong = []
        for rva, size, stored, extra in checks:
            now = dump[rva - text_rva:rva - text_rva + size] if rva >= text_rva else b""
            if len(now) != size:
                outside += 1
                continue
            if masked_hash(now) == stored:
                same += 1
                continue
            if taken_by_loader(now, extra):
                loader += 1
                continue
            prefix = hooks.get(rva)
            if prefix and now[0] == 0xE9:
                now = prefix + now[len(prefix):]
                if masked_hash(now) == stored:
                    hooked += 1
                    continue
            fresh = masked_hash(now)
            was = reference[rva:rva + size] if reference is not None else None
            wrong.append(f"  {rva:>7X}  {classify(now, was, size):16s} 0x{stored:016X} -> 0x{fresh:016X}")
            stale[(name, stored)] = fresh
        if wrong:
            print(f"--- {name} ({len(wrong)} of {len(checks)} checks differ) ---")
            print("\n".join(wrong) + "\n")

    print(f"{same + hooked + loader + outside + len(stale)} fingerprints in {len(tables)} files: {same} match, "
          f"{hooked} match with our own hook taken off, {loader} taken by the loader, {outside} not code, {len(stale)} differ.")
    for line in unread:
        print("cannot be read:", line)
    if stale and args.rewrite:
        for name in sorted({name for name, _ in stale}):
            path = REPO / name
            text = path.read_bytes()
            for (file, stored), fresh in stale.items():
                if file == name:
                    text = re.sub(rb"0x0*%Xull" % stored, b"0x%016XULL" % fresh, text, flags=re.IGNORECASE)
            path.write_bytes(text)
            print("rewrote", name)
    elif stale:
        print("Read the verdicts above, then re-run with --rewrite.")
    sys.exit(1 if stale or unread else 0)


if __name__ == "__main__":
    main()
