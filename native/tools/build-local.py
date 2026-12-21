"""Build HFE on your Windows PC without GitHub Actions. Python 3.10+."""
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
VERSION = "0.15.2"
DIGEST = "3a0ed1e8799a2f8ce2a6e6290a9ff22e6906f8227865911fb7ddedc3cc14cb0c"
ARCHIVE = f"zig-x86_64-windows-{VERSION}.zip"
URL = f"https://ziglang.org/download/{VERSION}/{ARCHIVE}"

def run(args, **kwargs):
    return subprocess.run([str(a) for a in args], check=True, **kwargs)

def sha256(path):
    with path.open("rb") as f:
        h = hashlib.sha256()
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
        return h.hexdigest()

def compiler():
    override = os.environ.get("ZIG")
    if override:
        zig = Path(override).resolve()
    else:
        cache = Path(os.environ.get("LOCALAPPDATA", Path.home())) / "HFE-build-tools" / VERSION
        cache.mkdir(parents=True, exist_ok=True)
        archive = cache / ARCHIVE
        if not archive.is_file() or sha256(archive) != DIGEST:
            with tempfile.NamedTemporaryFile(dir=cache, suffix=".download", delete=False) as f:
                temp = Path(f.name)
            try:
                print("Downloading checksum-pinned Zig from ziglang.org...", flush=True)
                urllib.request.urlretrieve(URL, temp)
                if sha256(temp) != DIGEST:
                    raise RuntimeError("Zig archive checksum mismatch")
                temp.replace(archive)
            finally:
                temp.unlink(missing_ok=True)
        zig = cache / f"zig-x86_64-windows-{VERSION}" / "zig.exe"
        if not zig.is_file():
            with zipfile.ZipFile(archive) as z:
                for member in z.infolist():
                    if not (cache / member.filename).resolve().is_relative_to(cache.resolve()):
                        raise RuntimeError("Invalid Zig archive member")
                z.extractall(cache)
    version = run([zig, "version"], capture_output=True, text=True).stdout.strip()
    if version != VERSION:
        raise RuntimeError(f"Expected Zig {VERSION}, got {version}")
    return zig

def source_label():
    try:
        top = run(["git", "rev-parse", "--show-toplevel"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
        if Path(top).resolve() != ROOT.parent.resolve():
            return "unverified-source"
        sha = run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
        dirty = run(["git", "status", "--porcelain", "--untracked-files=no"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
        if re.fullmatch(r"[0-9a-f]{40}|[0-9a-f]{64}", sha):
            return sha + ("-dirty" if dirty else "")
    except (OSError, subprocess.CalledProcessError):
        pass
    return "unverified-source"

def ammo_preflight(zig, work):
    # Run the repository fixtures unchanged on the local Windows target.
    # These are mocked/host checks, not proof of gameplay or full CI.
    tests = ("ammo_wheel", "ammo_wheel_render", "ammo_wheel_art",
             "ammo_wheel_native_input", "ammo_wheel_slots", "ammo_wheel_live",
             "ammo_wheel_shortcuts", "ammo_picker", "ammo_wheel_display", "ammo_column")
    # Zig 0.15.2 translates -O1 to ReleaseFast and implicitly defines
    # NDEBUG. These fixtures contain assert expressions with setup side
    # effects, so assertions MUST stay enabled in every test translation unit.
    base = [zig, "c++", "-std=c++17", "-target", "x86_64-windows-gnu",
            "-O1", "-UNDEBUG", "-include", ROOT / "tests" / "require-assertions.h"]
    for name in tests:
        exe = work / (name + ".exe")
        print("Testing " + name, flush=True)
        run([*base, "-Isdk", ROOT / "tests" / "host" / (name + ".cpp"), "-o", exe], cwd=ROOT)
        run([exe], cwd=ROOT)
    exe = work / "ammo-selector.exe"
    print("Testing mocked ammo selector", flush=True)
    run([*base, "-Itests/ammo", "-Isrc", "tests/ammo/selector.cpp",
         "src/json.cpp", "tests/host/io.cpp", "-o", exe], cwd=ROOT)
    run([exe], cwd=ROOT)
    exe = work / "spray-profiles.exe"
    print("Testing typed spray profile mapping", flush=True)
    run([*base, "-Isrc", "-Itests/host", "tests/host/spray_profiles.cpp",
         "tests/host/io.cpp", "src/json.cpp", "src/catalog.cpp", "-o", exe], cwd=ROOT)
    run([exe, "catalog"], cwd=ROOT)

def main():
    if sys.platform != "win32":
        raise SystemExit("Run this script on Windows x64.")
    run([sys.executable, ROOT / "tools" / "restore-runtime-data.py"], cwd=ROOT)
    zig = compiler()
    source = source_label()
    sources = sorted((ROOT / "src").glob("*.cpp"))
    if not sources:
        raise RuntimeError("Native source files not found")
    # Never package the tracked historical DLL or overwrite an installed mod.
    # Windows may briefly retain a crashed test executable in WER or a
    # scanner. Cleanup is best effort and must not mask the original error.
    with tempfile.TemporaryDirectory(prefix="hfe-local-", ignore_cleanup_errors=True) as work:
        ammo_preflight(zig, Path(work))
        fresh = Path(work) / "hfe_field_console.dll"
        print(f"Building HFE development DLL from {source}...", flush=True)
        run([zig, "c++", "-DHFE_RELEASE_UI", "-DHFE_DEV_CAPTURE=1", "-std=c++17",
             "-target", "x86_64-windows-gnu", "-shared", "-O2", "-s", "-Wall", "-Werror",
             "-Wno-unused-parameter", "-Isdk", *sources, "-o", fresh], cwd=ROOT)
        if not fresh.is_file():
            raise RuntimeError("Compiler did not produce a DLL")
        run([sys.executable, ROOT / "tools" / "package-ci.py", "--local-dll", fresh,
             "--local-source", source, "--local-ammo-tests"], cwd=ROOT)
    print("Experimental ZIP and build report:", ROOT.parent / "local-out")
    print("Focused ammo tests passed; full hosted CI not run. In-game verification required.")

if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        print(f"\nBuild stopped: command exited with status {error.returncode}.", file=sys.stderr)
        print(subprocess.list2cmdline([str(arg) for arg in error.cmd]), file=sys.stderr)
        print("No new experimental ZIP was produced by this failed command.", file=sys.stderr)
        sys.exit(1)
