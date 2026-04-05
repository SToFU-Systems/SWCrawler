#==============================================================================
# File: scripts/buildproject.py
# Description:
# Builds the WebSpider static library, shared FFI library, and sample CLI
# directly for VS Code without relying on an external project generator layer.
#
# Copyright (c) 2026 SToFU SYSTEMS S.L.
# This file is the intellectual property of SToFU SYSTEMS S.L.
# Distributed under the MIT License on an "AS IS" basis, without warranties
# or conditions of any kind. Use at your own risk. See LICENSE for details.
#==============================================================================

from __future__ import annotations

import argparse
import os
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
INCLUDE_ROOT = REPO_ROOT / "include"
SOURCE_ROOT = REPO_ROOT / "src"
OUTPUT_ROOT = REPO_ROOT / "artifacts"

LIBRARY_SOURCES = [
    Path("src/api/crawlapi.cpp"),
    Path("src/api/versionapi.cpp"),
    Path("src/core/crawlengine.cpp"),
    Path("src/core/crawlreport.cpp"),
    Path("src/core/htmlparser.cpp"),
    Path("src/core/keywordfilter.cpp"),
    Path("src/handlers/pagehandler.cpp"),
    Path("src/handlers/urlhandler.cpp"),
    Path("src/platform/curlruntime.cpp"),
    Path("src/platform/httpfetch.cpp"),
    Path("src/support/contenthash.cpp"),
    Path("src/support/stopwatch.cpp"),
    Path("src/support/texttools.cpp"),
    Path("src/support/urltools.cpp"),
]

FFI_SOURCES = [
    Path("src/api/capi.cpp"),
]

CLI_SOURCES = [
    Path("src/app/appmain.cpp"),
    Path("src/app/processdata.cpp"),
    Path("src/app/processrun.cpp"),
    Path("src/support/cliparser.cpp"),
    Path("src/support/consolesetup.cpp"),
]

WINDOWS_CURL_LIBRARIES = ["libcurl.lib", "libssl.lib", "libcrypto.lib", "zlib.lib"]
WINDOWS_SYSTEM_LIBRARIES = [
    "ws2_32.lib",
    "wldap32.lib",
    "crypt32.lib",
    "advapi32.lib",
    "user32.lib",
]


#==============================================================================
# Function: parse_arguments
# Description:
# Parses the command line accepted by the direct VS Code build driver.
# Returns:
#      Parsed script arguments.
#==============================================================================
def parse_arguments() -> argparse.Namespace:
    # Keep the CLI intentionally small because VS Code tasks are the primary entry point.
    parser = argparse.ArgumentParser(
        description="Build or clean the WebSpider static library, shared FFI library, and CLI."
    )
    parser.add_argument(
        "--configuration",
        default="Debug",
        choices=("Debug", "Release"),
        help="Build configuration to produce.",
    )
    parser.add_argument(
        "--clean",
        action="store_true",
        help="Remove generated output from the repository workspace.",
    )
    return parser.parse_args()


#==============================================================================
# Function: log_command
# Description:
# Renders a subprocess command as a shell-like string for build logs.
# Parameters:
#      command - [in] Command arguments passed to subprocess.
# Returns:
#      Human-readable command line.
#==============================================================================
def log_command(command: list[str]) -> str:
    # Quote every argument consistently so build logs stay copy-paste friendly.
    return shlex.join(str(part) for part in command)


#==============================================================================
# Function: run_command
# Description:
# Executes a subprocess and stops the build immediately on failure.
# Parameters:
#      command - [in] Executable plus arguments.
#      cwd     - [in,optional] Working directory for the subprocess.
#==============================================================================
def run_command(command: list[str], cwd: Path | None = None) -> None:
    # Echo the exact command before running it so VS Code terminals remain transparent.
    print(f"> {log_command(command)}")
    subprocess.run(command, cwd=cwd, check=True)


#==============================================================================
# Function: ensure_directory
# Description:
# Creates a directory tree when it does not already exist.
# Parameters:
#      path - [in] Directory path to create.
#==============================================================================
def ensure_directory(path: Path) -> None:
    # Create parent folders eagerly because the build writes objects and binaries into nested paths.
    path.mkdir(parents=True, exist_ok=True)


#==============================================================================
# Function: remove_path
# Description:
# Deletes a generated file or directory when it exists.
# Parameters:
#      path - [in] Generated path to remove safely.
#==============================================================================
def remove_path(path: Path) -> None:
    # Distinguish files from directories so cleanup remains explicit and predictable.
    if path.is_dir():
        shutil.rmtree(path)
    elif path.exists():
        path.unlink()


#==============================================================================
# Function: clean_outputs
# Description:
# Removes generated build folders and legacy generator residue from the
# workspace.
#==============================================================================
def clean_outputs() -> None:
    # Wipe generated output roots entirely so smoke reports and binaries never linger in the repository tree.
    targets = [
        OUTPUT_ROOT,
        REPO_ROOT / "build",
        REPO_ROOT / "CMakeFiles",
        REPO_ROOT / "CMakeCache.txt",
        REPO_ROOT / "cmake_install.cmake",
        REPO_ROOT / "compile_commands.json",
        REPO_ROOT / "out",
    ]

    for target in targets:
        if target.exists():
            print(f"Removing {target}")
            remove_path(target)


#==============================================================================
# Function: resolve_shared_library_name
# Description:
# Returns the host-specific filename for the FFI shared library package.
# Returns:
#      Shared library filename for the current host platform.
#==============================================================================
def resolve_shared_library_name() -> str:
    host_system = sys.platform
    if host_system.startswith("win"):
        return "webspider_ffi.dll"
    if host_system.startswith("linux"):
        return "libwebspider_ffi.so"
    if host_system == "darwin":
        return "libwebspider_ffi.dylib"

    raise RuntimeError(f"Unsupported host platform for shared library output: {host_system}")


#==============================================================================
# Function: resolve_shared_import_library_name
# Description:
# Returns the optional import library filename emitted alongside the shared
# library on platforms that use one.
# Returns:
#      Import library filename, or None when not applicable.
#==============================================================================
def resolve_shared_import_library_name() -> str | None:
    return "webspider_ffi.lib" if sys.platform.startswith("win") else None


#==============================================================================
# Function: resolve_windows_curl_root
# Description:
# Locates the local Windows curl-static package used by the supported MSVC build.
# Returns:
#      Package root that contains include/ and lib/ subdirectories.
#==============================================================================
def resolve_windows_curl_root() -> Path:
    # Allow callers to override the dependency root while keeping a useful default for this repository.
    candidates: list[Path] = []
    configured_root = os.environ.get("WEBSPIDER_CURL_ROOT")
    if configured_root:
        candidates.append(Path(configured_root))

    user_profile = os.environ.get("USERPROFILE")
    if user_profile:
        candidates.append(
            Path(user_profile)
            / ".nuget"
            / "packages"
            / "curl-static"
            / "1.0.6"
            / "build"
            / "native"
        )

    for candidate in candidates:
        include_header = candidate / "include" / "curl" / "curl.h"
        required_libs = [candidate / "lib" / name for name in WINDOWS_CURL_LIBRARIES]
        if include_header.is_file() and all(path.is_file() for path in required_libs):
            return candidate

    raise RuntimeError(
        "Unable to locate the Windows curl-static package. "
        "Set WEBSPIDER_CURL_ROOT to a directory that contains include/ and lib/."
    )


#==============================================================================
# Function: resolve_vcvars64
# Description:
# Finds the Visual Studio environment bootstrap script required for MSVC builds.
# Returns:
#      Full path to vcvars64.bat.
#==============================================================================
def resolve_vcvars64() -> Path:
    # Honor an already prepared Visual Studio installation when the environment exposes it.
    vs_install_dir = os.environ.get("VSINSTALLDIR")
    if vs_install_dir:
        candidate = Path(vs_install_dir) / "VC" / "Auxiliary" / "Build" / "vcvars64.bat"
        if candidate.is_file():
            return candidate

    # Query the Visual Studio installer first because it returns the latest compatible installation.
    vswhere = Path(r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe")
    if vswhere.is_file():
        result = subprocess.run(
            [
                str(vswhere),
                "-latest",
                "-products",
                "*",
                "-requires",
                "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                "-find",
                r"VC\Auxiliary\Build\vcvars64.bat",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        candidate_text = result.stdout.strip()
        if candidate_text:
            candidate = Path(candidate_text.splitlines()[-1].strip())
            if candidate.is_file():
                return candidate

    # Fall back to the default Visual Studio 2022 installation path used on the verified machine.
    candidate = Path(
        r"C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
    )
    if candidate.is_file():
        return candidate

    raise RuntimeError("Unable to locate vcvars64.bat. Install Visual Studio with C++ tools.")


#==============================================================================
# Function: write_windows_build_script
# Description:
# Materializes a temporary batch file that compiles and links the project after
# the MSVC environment is initialized.
# Parameters:
#      configuration - [in] Active build configuration.
#      binary_dir    - [in] Output directory for the CLI and shared library.
#      library_dir   - [in] Output directory for the static and import libraries.
#      object_root   - [in] Object-file root directory.
#      curl_root     - [in] curl-static package root.
#      vcvars_path   - [in] Path to vcvars64.bat.
# Returns:
#      Temporary batch-file path.
#==============================================================================
def write_windows_build_script(
    configuration: str,
    binary_dir: Path,
    library_dir: Path,
    object_root: Path,
    curl_root: Path,
    vcvars_path: Path,
) -> Path:
    # Separate static-library, FFI, and application objects so incremental rebuilds remain easy to inspect.
    library_object_dir = object_root / "library"
    ffi_object_dir = object_root / "ffi"
    app_object_dir = object_root / "app"
    ensure_directory(library_object_dir)
    ensure_directory(ffi_object_dir)
    ensure_directory(app_object_dir)

    library_output = library_dir / "webspider.lib"
    ffi_output = binary_dir / resolve_shared_library_name()
    ffi_import_output = library_dir / resolve_shared_import_library_name()
    executable_output = binary_dir / "WebSpider.exe"
    library_pdb = object_root / "library.pdb"
    ffi_pdb = object_root / "ffi.pdb"
    app_pdb = object_root / "app.pdb"
    library_objects = [library_object_dir / f"{source.stem}.obj" for source in LIBRARY_SOURCES]
    ffi_objects = [ffi_object_dir / f"{source.stem}.obj" for source in FFI_SOURCES]
    app_objects = [app_object_dir / f"{source.stem}.obj" for source in CLI_SOURCES]

    include_flags = [
        f'/I"{INCLUDE_ROOT}"',
        f'/I"{SOURCE_ROOT}"',
        f'/I"{curl_root / "include"}"',
    ]

    compile_flags = [
        "cl",
        "/nologo",
        "/c",
        "/std:c++20",
        "/permissive-",
        "/EHsc",
        "/utf-8",
        "/W4",
        "/WX",
        "/Zc:__cplusplus",
        "/DUNICODE",
        "/D_UNICODE",
        "/DCURL_STATICLIB",
    ]

    # Tune optimization and debug info per configuration so VS Code launches the expected binary shape.
    if configuration == "Debug":
        compile_flags.extend(["/MT", "/Od", "/Zi", "/DWEBSPIDER_DEBUG"])
        link_flags = ["link", "/NOLOGO", "/DEBUG", "/SUBSYSTEM:CONSOLE"]
        dll_link_flags = ["link", "/NOLOGO", "/DLL", "/DEBUG"]
    else:
        compile_flags.extend(["/MT", "/O2", "/DNDEBUG"])
        link_flags = ["link", "/NOLOGO", "/OPT:REF", "/OPT:ICF", "/SUBSYSTEM:CONSOLE"]
        dll_link_flags = ["link", "/NOLOGO", "/DLL", "/OPT:REF", "/OPT:ICF"]

    script_lines = [
        "@echo off",
        "setlocal enableextensions",
        f'call "{vcvars_path}" >nul || exit /b 1',
    ]

    # Compile every library translation unit into a dedicated object file for clear dependency boundaries.
    for source, obj_path in zip(LIBRARY_SOURCES, library_objects):
        command = " ".join(
            compile_flags
            + include_flags
            + [f'/Fd"{library_pdb}"', f'/Fo"{obj_path}"', f'"{REPO_ROOT / source}"']
        )
        script_lines.append(f"{command} || exit /b 1")

    # Archive the crawler engine objects into a reusable static library artifact.
    archive_command = " ".join(
        ["lib", "/nologo", f'/OUT:"{library_output}"']
        + [f'"{path}"' for path in library_objects]
    )
    script_lines.append(f"{archive_command} || exit /b 1")

    # Compile and link the C ABI wrapper into a shared library for foreign-language bindings.
    for source, obj_path in zip(FFI_SOURCES, ffi_objects):
        command = " ".join(
            compile_flags
            + ["/DWEBSPIDER_C_EXPORTS"]
            + include_flags
            + [f'/Fd"{ffi_pdb}"', f'/Fo"{obj_path}"', f'"{REPO_ROOT / source}"']
        )
        script_lines.append(f"{command} || exit /b 1")

    dll_link_command = " ".join(
        dll_link_flags
        + [f'/OUT:"{ffi_output}"', f'/IMPLIB:"{ffi_import_output}"']
        + [f'"{path}"' for path in ffi_objects]
        + [f'"{library_output}"']
        + [f'"{curl_root / "lib" / name}"' for name in WINDOWS_CURL_LIBRARIES]
        + WINDOWS_SYSTEM_LIBRARIES
    )
    script_lines.append(f"{dll_link_command} || exit /b 1")

    # Compile the sample CLI separately so it depends only on the public library surface.
    for source, obj_path in zip(CLI_SOURCES, app_objects):
        command = " ".join(
            compile_flags
            + include_flags
            + [f'/Fd"{app_pdb}"', f'/Fo"{obj_path}"', f'"{REPO_ROOT / source}"']
        )
        script_lines.append(f"{command} || exit /b 1")

    # Link the final executable against the generated library plus the local curl stack.
    link_command = " ".join(
        link_flags
        + [f'/OUT:"{executable_output}"']
        + [f'"{path}"' for path in app_objects]
        + [f'"{library_output}"']
        + [f'"{curl_root / "lib" / name}"' for name in WINDOWS_CURL_LIBRARIES]
        + WINDOWS_SYSTEM_LIBRARIES
    )
    script_lines.append(f"{link_command} || exit /b 1")

    handle = tempfile.NamedTemporaryFile(delete=False, suffix=".cmd", mode="w", encoding="ascii")
    with handle:
        handle.write("\r\n".join(script_lines) + "\r\n")

    return Path(handle.name)


#==============================================================================
# Function: build_windows
# Description:
# Builds WebSpider with MSVC for the active Windows host.
# Parameters:
#      configuration - [in] Active build configuration.
#==============================================================================
def build_windows(configuration: str) -> None:
    # Keep the CLI, shared library, and static library under the same configuration folder used by VS Code launch profiles.
    binary_dir = OUTPUT_ROOT / configuration
    library_dir = binary_dir / "lib"
    object_root = OUTPUT_ROOT / "obj" / "windows" / configuration
    ensure_directory(binary_dir)
    ensure_directory(library_dir)
    ensure_directory(object_root)

    curl_root = resolve_windows_curl_root()
    vcvars_path = resolve_vcvars64()
    build_script = write_windows_build_script(
        configuration, binary_dir, library_dir, object_root, curl_root, vcvars_path
    )

    # Run the temporary batch once so the compiler environment is initialized only for this build session.
    try:
        run_command(["cmd.exe", "/d", "/c", str(build_script)], cwd=REPO_ROOT)
    finally:
        remove_path(build_script)

    
#==============================================================================
# Function: query_pkg_config
# Description:
# Reads compiler or linker flags for libcurl from pkg-config on Unix-like hosts.
# Parameters:
#      flag_name - [in] pkg-config flag group to request.
# Returns:
#      Tokenized flag list.
#==============================================================================
def query_pkg_config(flag_name: str) -> list[str]:
    # Use pkg-config as the single source of truth so Linux distributions can provide their own curl layout.
    result = subprocess.run(
        ["pkg-config", flag_name, "libcurl"],
        capture_output=True,
        text=True,
        check=False,
    )
    if result.returncode != 0:
        raise RuntimeError(
            "Unable to query libcurl with pkg-config. Install pkg-config and the libcurl development package."
        )

    return shlex.split(result.stdout.strip())


#==============================================================================
# Function: build_unix
# Description:
# Builds WebSpider with the host Unix-style compiler toolchain.
# Parameters:
#      configuration - [in] Active build configuration.
#==============================================================================
def build_unix(configuration: str) -> None:
    # Use the developer-selected compiler when CXX is set, otherwise fall back to the platform-default C++ compiler.
    compiler = os.environ.get("CXX", "c++")
    archiver = os.environ.get("AR", "ar")
    if shutil.which(compiler) is None:
        raise RuntimeError(f"Compiler '{compiler}' was not found in PATH.")
    if shutil.which(archiver) is None:
        raise RuntimeError(f"Archiver '{archiver}' was not found in PATH.")

    binary_dir = OUTPUT_ROOT / configuration
    library_dir = binary_dir / "lib"
    library_object_dir = OUTPUT_ROOT / "obj" / "unix" / configuration / "library"
    ffi_object_dir = OUTPUT_ROOT / "obj" / "unix" / configuration / "ffi"
    app_object_dir = OUTPUT_ROOT / "obj" / "unix" / configuration / "app"
    ensure_directory(binary_dir)
    ensure_directory(library_dir)
    ensure_directory(library_object_dir)
    ensure_directory(ffi_object_dir)
    ensure_directory(app_object_dir)

    library_output = library_dir / "libwebspider.a"
    shared_library_output = binary_dir / resolve_shared_library_name()
    executable_output = binary_dir / "WebSpider"
    curl_cflags = query_pkg_config("--cflags")
    curl_libs = query_pkg_config("--libs")

    compile_flags = [
        compiler,
        "-std=c++20",
        "-Wall",
        "-Wextra",
        "-Wpedantic",
        "-Werror",
        "-fPIC",
        "-pthread",
        f"-I{INCLUDE_ROOT}",
        f"-I{SOURCE_ROOT}",
        *curl_cflags,
    ]

    # Match the Windows configuration split so Debug stays easy to debug and Release stays optimized.
    if configuration == "Debug":
        compile_flags.extend(["-O0", "-g"])
    else:
        compile_flags.extend(["-O2", "-DNDEBUG"])

    library_objects: list[Path] = []

    # Compile the library one translation unit at a time so compiler diagnostics stay tied to a single file.
    for source in LIBRARY_SOURCES:
        object_path = library_object_dir / f"{source.stem}.o"
        library_objects.append(object_path)
        run_command(
            compile_flags + ["-c", str(REPO_ROOT / source), "-o", str(object_path)],
            cwd=REPO_ROOT,
        )

    # Archive the reusable crawler library before building the sample CLI.
    run_command(
        [archiver, "rcs", str(library_output), *[str(path) for path in library_objects]],
        cwd=REPO_ROOT,
    )

    ffi_objects: list[Path] = []

    # Compile the stable C ABI wrapper separately so it can be linked into a shared library.
    for source in FFI_SOURCES:
        object_path = ffi_object_dir / f"{source.stem}.o"
        ffi_objects.append(object_path)
        run_command(
            compile_flags + ["-DWEBSPIDER_C_EXPORTS", "-c", str(REPO_ROOT / source), "-o", str(object_path)],
            cwd=REPO_ROOT,
        )
 
    # Link the foreign-language binding surface into a shared library artifact.
    if sys.platform == "darwin":
        run_command(
            [
                compiler,
                "-dynamiclib",
                "-pthread",
                "-o",
                str(shared_library_output),
                *[str(path) for path in ffi_objects],
                str(library_output),
                *curl_libs,
            ],
            cwd=REPO_ROOT,
        )
    else:
        run_command(
            [
                compiler,
                "-shared",
                "-pthread",
                "-o",
                str(shared_library_output),
                *[str(path) for path in ffi_objects],
                str(library_output),
                *curl_libs,
            ],
            cwd=REPO_ROOT,
        )

    app_objects: list[Path] = []

    # Compile the CLI separately so it remains a thin consumer of the generated library.
    for source in CLI_SOURCES:
        object_path = app_object_dir / f"{source.stem}.o"
        app_objects.append(object_path)
        run_command(
            compile_flags + ["-c", str(REPO_ROOT / source), "-o", str(object_path)],
            cwd=REPO_ROOT,
        )

    # Link the executable against the static library and the curl flags reported by pkg-config.
    run_command(
        [
            compiler,
            "-pthread",
            "-o",
            str(executable_output),
            *[str(path) for path in app_objects],
            str(library_output),
            *curl_libs,
        ],
        cwd=REPO_ROOT,
    )

#==============================================================================
# Function: main
# Description:
# Entry point for the direct VS Code build driver.
# Returns:
#      Process exit code.
#==============================================================================
def main() -> int:
    # Parse the request first so cleanup and build execution share one narrow public surface.
    args = parse_arguments()

    if args.clean:
        clean_outputs()
        return 0

    host_system = sys.platform

    # Route to the native compiler path that matches the current operating system.
    if host_system.startswith("win"):
        build_windows(args.configuration)
        return 0

    if host_system.startswith("linux") or host_system == "darwin":
        build_unix(args.configuration)
        return 0

    raise RuntimeError(f"Unsupported host platform: {host_system}")


if __name__ == "__main__":
    # Convert build failures into a clean non-zero exit code for VS Code tasks.
    try:
        raise SystemExit(main())
    except (RuntimeError, subprocess.CalledProcessError) as error:
        print(f"Build failed: {error}", file=sys.stderr)
        raise SystemExit(1)
