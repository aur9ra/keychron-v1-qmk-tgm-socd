#!/usr/bin/env python3
"""Adapt QMK's compile_commands.json for clangd in this repository.

Generate QMK's database first:

(cd "$QMK_DIR" && qmk compile -kb <keyboard> -km tgm_socd --compiledb)

Then run this script from this repository.

The four QMK translation units are remapped onto this repo:

    src/socd_resolver.c                          <- keymaps/tgm_socd/socd_resolver.c
    src/interface/socd.c                         <- keymaps/tgm_socd/socd.c
    keyboards/keychron-v1/socd_rgb_indicators.c  <- keymaps/tgm_socd/socd_rgb_indicators.c
    keyboards/keychron-v1/keymap.c               <- quantum/keymap_introspection.c

clangd uses the local source files, headers, and config.h directly,
without requiring synchronization with the QMK checkout after each edit.

QMK-generated headers reside in .build. After `qmk clean`, repeat
the --compiledb build to regenerate them.
"""

import json
import subprocess
import sys
from pathlib import Path
from typing import NamedTuple, NoReturn, TypedDict

REPO = Path(__file__).resolve().parent
KEYMAP_NAME = "tgm_socd"
DEFAULT_KEYBOARD_PATH = "keychron/v1/ansi_encoder"
DEFAULT_KB_SRC = "keyboards/keychron-v1"
LEGACY_KB_SRC = "kc-v1-src"
ENV_KEYS = ("QMK_DIR", "KEYBOARD_PATH", "KB_SRC")


class SourceMapping(NamedTuple):
    qmk_file: str
    local_file: Path


class CompileCommand(TypedDict):
    directory: str
    file: str
    arguments: list[str]


def die(message) -> NoReturn:
    sys.exit(f"error: {message}")


def load_env(path):
    # preserve shell expansion and quoting while keeping .env output off stdout
    if not path.is_file():
        die(f"{path} not found; copy .env.example to .env and set QMK_DIR")
    script = (
        'source "$1" >&2 || exit $?; shift; '
        'for key in "$@"; do printf "%s\\0" "${!key-}"; done'
    )
    argv = ["bash", "-c", script, "bash", str(path), *ENV_KEYS]
    try:
        result = subprocess.run(argv, capture_output=True, check=False)
    except OSError as exc:
        die(f"could not run bash to read {path}: {exc}")
    if result.returncode != 0:
        detail = result.stderr.decode("utf-8", errors="replace").strip()
        die(f"could not source {path}" + (f": {detail}" if detail else ""))
    return dict(
        zip(ENV_KEYS, result.stdout.decode("utf-8", "surrogateescape").split("\0"))
    )


def adapt_arguments(args, template_file, repo_file, keymap_dir, repo_config):
    keymap_config = f"{keymap_dir}/config.h"
    adapted = []
    i = 0
    while i < len(args):
        arg = args[i]
        next_arg = args[i + 1] if i + 1 < len(args) else None
        if arg == template_file:
            adapted.append(str(repo_file))
        elif arg == "-include" and next_arg == keymap_config:
            adapted.extend([arg, str(repo_config)])
            i += 1
        elif arg == f'-DQMK_KEYMAP_CONFIG_H="{keymap_config}"':
            adapted.append(f'-DQMK_KEYMAP_CONFIG_H="{repo_config}"')
        # keep compiler warnings as warnings in the editor
        elif arg not in (f"-I{keymap_dir}", "-Werror"):
            adapted.append(arg)
        i += 1
    return adapted


def main():
    env = load_env(REPO / ".env")

    qmk_dir_env = env.get("QMK_DIR", "").strip()
    if not qmk_dir_env:
        die("QMK_DIR is not set in .env")
    qmk_dir = Path(qmk_dir_env).expanduser()
    qmk_dir = (qmk_dir if qmk_dir.is_absolute() else REPO / qmk_dir).resolve()
    if not qmk_dir.is_dir():
        die(f"QMK_DIR is not a directory: {qmk_dir}")

    keyboard_path = env.get("KEYBOARD_PATH") or DEFAULT_KEYBOARD_PATH
    kb_src = env.get("KB_SRC") or DEFAULT_KB_SRC
    # resolve the pre-rename layout: a .env from before the move still says kc-v1-src
    if kb_src == LEGACY_KB_SRC and not (REPO / LEGACY_KB_SRC).is_dir():
        kb_src = DEFAULT_KB_SRC
    keymap_dir = f"keyboards/{keyboard_path}/keymaps/{KEYMAP_NAME}"
    repo_config = REPO / kb_src / "config.h"

    qmk_db_path = qmk_dir / "compile_commands.json"
    if not qmk_db_path.is_file():
        die(
            f"{qmk_db_path} not found; generate it with:\n  cd {qmk_dir}\n"
            f"  qmk compile -kb {keyboard_path} -km {KEYMAP_NAME} --compiledb"
        )
    try:
        qmk_db = json.loads(qmk_db_path.read_text())
    except (OSError, json.JSONDecodeError) as exc:
        die(f"could not read {qmk_db_path}: {exc}")
    if not isinstance(qmk_db, list):
        die(f"{qmk_db_path} is not a JSON array")
    templates = {entry["file"]: entry for entry in qmk_db if "file" in entry}

    mappings = [
        SourceMapping(
            qmk_file=f"{keymap_dir}/socd_resolver.c",
            local_file=REPO / "src" / "socd_resolver.c",
        ),
        SourceMapping(
            qmk_file=f"{keymap_dir}/socd.c",
            local_file=REPO / "src" / "interface" / "socd.c",
        ),
        SourceMapping(
            qmk_file=f"{keymap_dir}/socd_rgb_indicators.c",
            local_file=REPO / kb_src / "socd_rgb_indicators.c",
        ),
        SourceMapping(
            qmk_file="quantum/keymap_introspection.c",
            local_file=REPO / kb_src / "keymap.c",
        ),
    ]

    entries: list[CompileCommand] = []
    for mapping in mappings:
        if not mapping.local_file.is_file():
            die(f"local source not found: {mapping.local_file}")
        template = templates.get(mapping.qmk_file)
        if template is None:
            die(f"no QMK entry for {mapping.qmk_file}; regenerate with --compiledb")
        args = template.get("arguments")
        if not args:
            die(f"QMK entry for {mapping.qmk_file} has no arguments")
        args = adapt_arguments(
            args, mapping.qmk_file, mapping.local_file, keymap_dir, repo_config
        )
        if str(mapping.local_file) not in args:
            die(f"failed to rewrite source argument for {mapping.qmk_file}")
        # prioritize local headers over QMK's copies; -I src lets the
        # adapter in src/interface include the resolver headers from src/
        args[1:1] = [f"-I{REPO / 'src'}", f"-I{REPO / 'src' / 'interface'}", f"-I{REPO / kb_src}"]
        entries.append(
            {
                "directory": template["directory"],
                "file": str(mapping.local_file),
                "arguments": args,
            }
        )

    out_path = REPO / "compile_commands.json"
    tmp_path = out_path.with_name(out_path.name + ".tmp")
    tmp_path.write_text(json.dumps(entries, indent=2) + "\n")
    tmp_path.replace(out_path)
    print(f"wrote {out_path} ({len(entries)} entries) from {qmk_db_path}")


if __name__ == "__main__":
    main()
