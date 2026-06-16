#!/usr/bin/env python3
"""
Build helper utility for HaloOS project.
Provides convenience functions for building, cleaning, and managing the project.
"""

import argparse
import os
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parent.parent
BUILD_DIR = PROJECT_ROOT / "build"


def run_command(cmd: list[str], cwd: Path | None = None) -> int:
    """Run a shell command and stream output."""
    print(f"[CMD] {' '.join(cmd)}")
    result = subprocess.run(cmd, cwd=cwd or PROJECT_ROOT)
    return result.returncode


def cmd_configure(args: argparse.Namespace) -> int:
    """Run CMake configure step."""
    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    cmake_args = ["cmake", ".."]
    if args.debug:
        cmake_args.append("-DCMAKE_BUILD_TYPE=Debug")
    else:
        cmake_args.append("-DCMAKE_BUILD_TYPE=Release")
    if args.generator:
        cmake_args.extend(["-G", args.generator])
    return run_command(cmake_args, cwd=BUILD_DIR)


def cmd_build(args: argparse.Namespace) -> int:
    """Run the build step."""
    if not (BUILD_DIR / "CMakeCache.txt").exists():
        print("Build directory not configured. Running configure first...")
        ret = cmd_configure(args)
        if ret != 0:
            return ret
    build_args = ["cmake", "--build", ".", "-j", str(args.jobs)]
    return run_command(build_args, cwd=BUILD_DIR)


def cmd_clean(args: argparse.Namespace) -> int:
    """Clean the build directory."""
    if args.full:
        if BUILD_DIR.exists():
            import shutil
            shutil.rmtree(BUILD_DIR)
            print(f"Removed {BUILD_DIR}")
    else:
        if (BUILD_DIR / "CMakeCache.txt").exists():
            return run_command(["cmake", "--build", ".", "--target", "clean"], cwd=BUILD_DIR)
        print("No build cache found. Nothing to clean.")
    return 0


def cmd_rebuild(args: argparse.Namespace) -> int:
    """Clean and rebuild."""
    ret = cmd_clean(args)
    if ret != 0:
        return ret
    return cmd_build(args)


def cmd_info(args: argparse.Namespace) -> int:
    """Show project information."""
    print(f"Project Root : {PROJECT_ROOT}")
    print(f"Build Dir    : {BUILD_DIR}")
    print(f"Python       : {sys.version}")

    src_dirs = ["inc", "src", "config_plug_in"]
    for d in src_dirs:
        p = PROJECT_ROOT / d
        if p.exists():
            file_count = sum(1 for _ in p.rglob("*") if _.is_file())
            print(f"  {d}/ : {file_count} files")

    if BUILD_DIR.exists():
        size = sum(f.stat().st_size for f in BUILD_DIR.rglob("*") if f.is_file())
        print(f"Build dir size: {size / 1024 / 1024:.1f} MB")
    else:
        print("Build dir: not created")

    return 0


def main() -> None:
    parser = argparse.ArgumentParser(
        description="HaloOS Build Helper",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  %(prog)s configure          # Configure with CMake (Release)
  %(prog)s configure --debug  # Configure with CMake (Debug)
  %(prog)s build              # Build the project
  %(prog)s build -j8          # Build with 8 parallel jobs
  %(prog)s clean              # Clean build artifacts
  %(prog)s clean --full       # Remove entire build directory
  %(prog)s rebuild            # Clean and rebuild
  %(prog)s info               # Show project info
        """,
    )
    subparsers = parser.add_subparsers(dest="command", help="Available commands")

    # configure
    p_configure = subparsers.add_parser("configure", help="Run CMake configure")
    p_configure.add_argument("--debug", action="store_true", help="Debug build")
    p_configure.add_argument("-G", "--generator", type=str, help="CMake generator")

    # build
    p_build = subparsers.add_parser("build", help="Build the project")
    p_build.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 4, help="Parallel jobs")
    p_build.add_argument("--debug", action="store_true", help="Debug build")

    # clean
    p_clean = subparsers.add_parser("clean", help="Clean build artifacts")
    p_clean.add_argument("--full", action="store_true", help="Remove entire build directory")

    # rebuild
    p_rebuild = subparsers.add_parser("rebuild", help="Clean and rebuild")
    p_rebuild.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 4, help="Parallel jobs")
    p_rebuild.add_argument("--debug", action="store_true", help="Debug build")
    p_rebuild.add_argument("--full", action="store_true", help="Full clean before rebuild")

    # info
    subparsers.add_parser("info", help="Show project information")

    args = parser.parse_args()

    if args.command is None:
        parser.print_help()
        sys.exit(0)

    commands = {
        "configure": cmd_configure,
        "build": cmd_build,
        "clean": cmd_clean,
        "rebuild": cmd_rebuild,
        "info": cmd_info,
    }

    handler = commands.get(args.command)
    if handler:
        sys.exit(handler(args))


if __name__ == "__main__":
    main()