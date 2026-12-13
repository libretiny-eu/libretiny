# XR806 needs the image tools (elf2bin) and the flasher of ltchiptool, which no release has yet.
# The released version passes the version check in main.py, so the installed one is checked by its XR806
# support and replaced by the branch of the pending pull request when it lacks it. main.py runs this for
# every target, including "nobuild" uploads, which skip the family script.

import subprocess

from platformio.platform.board import PlatformBoardConfig
from SCons.Script import DefaultEnvironment, Environment

env: Environment = DefaultEnvironment()
board: PlatformBoardConfig = env.BoardConfig()

LTCHIPTOOL_XR806 = "git+https://github.com/bavci1988/ltchiptool@9b530a5b57d4838876613765114c8d0e02e62783"

if board.get("build.family") == "XR806":
    has_xr806 = subprocess.run(
        [
            env.subst("${LTPYTHONEXE}"),
            "-c",
            "import sys; from ltchiptool.soc.xr806.binary import XR806Binary; "
            "sys.exit('elf2bin' not in XR806Binary.__dict__)",
        ],
        capture_output=True,
    )
    if has_xr806.returncode != 0:
        try:
            env.RunCommand(
                *env["LTPIPCMD"]("install", "-U", f"ltchiptool @ {LTCHIPTOOL_XR806}"),
                message="LibreTiny: Installing ltchiptool with XR806 support",
            )
        except Exception as e:
            env.PrintCommandError(
                e,
                message="LibreTiny: Error! Couldn't install ltchiptool with XR806 support",
            )
            raise SystemExit(1)
