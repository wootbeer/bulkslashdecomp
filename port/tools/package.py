"""Makes what players download: build/release/BulkSlash-vN-windows-x64.zip and BulkSlash-vN-linux-x86_64.tar.gz

    python3 port/tools/package.py [windows] [linux] [android] [android-unsigned] [android-sources]

Runs on Linux, after port/tools/translate.py. Windows: with MinGW (apt install gcc-mingw-w64-x86-64-posix). Linux and the
Steam Deck: in Docker, in the Steam Runtime 3 of Valve, so that it starts on systems from 2020 on. Checks that
neither program needs a library that a player may not have. The version is the one in port/CMakeLists.txt.

Android, on any system: needs git, and Android's SDK (ANDROID_HOME) with its NDK. It makes BulkSlash-vN-android.apk if
port/android/keystore.properties names a key to sign it with, else BulkSlash-vN-android-test.apk, which is another app to
the phone. android-unsigned makes the release for .github/workflows/sign-android.yml. android-sources only gets SDL and libadrenotools, for Android Studio (open port/android there).
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zipfile

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(ROOT, "build", "release")
SDL = "SDL3-3.2.20"
SDL_URL = f"https://github.com/libsdl-org/SDL/releases/download/release-3.2.20/{SDL}.tar.gz"
SDL_SHA = "467600ae090dd28616fa37369faf4e3143198ff1da37729b552137e47f751a67"
# newer than on a PC: 3.2 can't go on when Android took the window away. With the changes in port/android/sdl
ANDROID_SDL = "SDL3-3.4.16"
ANDROID_SDL_SHA = "7322236cd12090c3eb40b9728be4d49c76f66ad17d04369584d4ecad5cf77c68"
ADRENOTOOLS = "8fae8ce254dfc1344527e05301e43f37dea2df80"
IMAGE = "registry.gitlab.steamos.cloud/steamrt/sniper/sdk"
GLIBC = (2, 31)

# part of every Windows, and of every Linux with glibc
WINDOWS_HAS = {"advapi32", "gdi32", "imm32", "kernel32", "msvcrt", "ole32", "oleaut32", "setupapi", "shell32", "user32",
               "version", "winmm"}
LINUX_HAS = {"libc.so.6", "libm.so.6", "libdl.so.2", "libpthread.so.0", "librt.so.1", "ld-linux-x86-64.so.2"}


def run(*command):
    done = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if done.returncode:
        sys.exit(f"{done.stdout[-3000:]}\nerror: {command[0]} failed")
    return done.stdout


def sdl():
    folder = os.path.join(OUT, SDL)
    if not os.path.isdir(folder):
        print("SDL")
        data = urllib.request.urlopen(SDL_URL).read()
        if hashlib.sha256(data).hexdigest() != SDL_SHA:
            sys.exit("error: this is not the SDL that was expected")
        with open(folder + ".tar.gz", "wb") as f:
            f.write(data)
        with tarfile.open(folder + ".tar.gz") as t:
            t.extractall(OUT)
    run("cmake", "-DSDL_FOLDER=" + folder, "-P", os.path.join(ROOT, "port", "sdl_patch.cmake"))
    return folder


def build(to, source, sdl_source, *more):
    return (["cmake", "-S", source + "/port", "-B", to, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
             "-DCMAKE_DISABLE_FIND_PACKAGE_SDL3=ON", "-DFETCHCONTENT_SOURCE_DIR_SDL3=" + sdl_source, *more],
            ["cmake", "--build", to, "--target", "bulkslash"])


def windows():
    to = os.path.join(OUT, "windows")
    for command in build(to, ROOT, sdl(), "-DCMAKE_TOOLCHAIN_FILE=" + os.path.join(ROOT, "port", "mingw.cmake")):
        run(*command)
    program = os.path.join(to, "bulkslash.exe")
    needs = set(re.findall(r"DLL Name: (\S+)\.dll", run("x86_64-w64-mingw32-objdump", "-p", program), re.I))
    extra = {n for n in needs if n.lower() not in WINDOWS_HAS}
    if extra:
        sys.exit(f"error: bulkslash.exe needs {extra}")
    return program


def linux():
    to = os.path.join(OUT, "linux")
    os.makedirs(to, exist_ok=True)
    sdl()
    commands = build("/out/linux", "/src", "/out/" + SDL) + (["strip", "--strip-debug", "-o", "/out/linux/release", "/out/linux/bulkslash"],)
    # only the folder for releases can be written, and nothing comes from the network
    run("docker", "run", "--rm", "--network", "none", "-u", f"{os.getuid()}:{os.getgid()}", "-e", "HOME=/tmp",
        "-v", ROOT + ":/src:ro", "-v", OUT + ":/out", IMAGE, "bash", "-ec", "\n".join(" ".join(c) for c in commands))
    program = os.path.join(to, "release")
    needs = set(re.findall(r"NEEDED.*\[(.+)\]", run("readelf", "-d", program)))
    if needs - LINUX_HAS:
        sys.exit(f"error: bulkslash needs {needs - LINUX_HAS}")
    newest = max(tuple(map(int, v)) for v in re.findall(r"GLIBC_(\d+)\.(\d+)", run("objdump", "-T", program)))
    if newest > GLIBC:
        sys.exit(f"error: bulkslash needs glibc {newest}")
    return program


def android_sources():
    """SDL and libadrenotools (it opens a Vulkan driver that the player chose), in build/release/android/"""
    folder = os.path.join(OUT, "android")
    os.makedirs(folder, exist_ok=True)
    source = os.path.join(folder, ANDROID_SDL)
    patches = os.path.join(ROOT, "port", "android", "sdl")
    names = sorted(os.listdir(patches))
    with_them = hashlib.sha256(b"".join(open(os.path.join(patches, n), "rb").read() for n in names)).hexdigest()
    stamp = os.path.join(source, "bulkslash-changes")
    if os.path.isdir(source) and not (os.path.exists(stamp) and open(stamp).read() == with_them):
        shutil.rmtree(source)               # its changes were others
    if not os.path.isdir(source):
        data = urllib.request.urlopen(f"https://github.com/libsdl-org/SDL/releases/download/release-3.4.16/{ANDROID_SDL}.tar.gz").read()
        if hashlib.sha256(data).hexdigest() != ANDROID_SDL_SHA:
            sys.exit("error: this is not the SDL that was expected")
        with open(source + ".tar.gz", "wb") as f:
            f.write(data)
        with tarfile.open(source + ".tar.gz") as t:
            t.extractall(folder + "/new")
        fresh = os.path.join(folder, "new", ANDROID_SDL)
        # git would leave out what is ignored by the repository around it: it mustn't find one
        alone = dict(os.environ, GIT_CEILING_DIRECTORIES=os.path.join(folder, "new"))
        for name in names:
            if subprocess.run(["git", "apply", os.path.join(patches, name)], cwd=fresh, env=alone).returncode:
                sys.exit(f"error: {name} doesn't fit")
        run("cmake", "-DSDL_FOLDER=" + fresh, "-P", os.path.join(ROOT, "port", "sdl_patch.cmake"))
        with open(os.path.join(fresh, "bulkslash-changes"), "w") as f:
            f.write(with_them)
        # what Gradle compiled from the SDL before doesn't go with this one: the build would stop
        shutil.rmtree(os.path.join(ROOT, "port", "android", "app", ".cxx"), ignore_errors=True)
        os.rename(fresh, source)
    tools = os.path.join(folder, "libadrenotools")
    if not os.path.isdir(tools):
        run("git", "clone", "https://github.com/bylaws/libadrenotools.git", tools)
        run("git", "-C", tools, "checkout", ADRENOTOOLS)
        run("git", "-C", tools, "submodule", "update", "--init", "--recursive")


def android(version, unsigned=False):
    android_sources()
    project = os.path.join(ROOT, "port", "android")
    signed = os.path.exists(os.path.join(project, "keystore.properties"))
    if unsigned and signed:
        sys.exit("error: with keystore.properties the .apk is signed here: use android")
    kind, name = ("release", "") if signed else ("release", "-unsigned") if unsigned else ("debug", "-test")
    gradle = os.environ.get("GRADLE") or os.path.join(project, "gradlew.bat" if os.name == "nt" else "gradlew")
    for old in ("outputs", "intermediates/incremental"):        # an .apk that is written over keeps holes
        shutil.rmtree(os.path.join(project, "app", "build", old), ignore_errors=True)
    run(gradle, "-p", project, "assemble" + kind.capitalize())
    made = os.path.join(OUT, f"BulkSlash-v{version}-android{name}.apk")
    shutil.copy(os.path.join(project, "app", "build", "outputs", "apk", kind, f"app-{kind}{name if unsigned else ''}.apk"), made)
    say(made)


def say(made):
    with open(made, "rb") as f:
        print(f"{hashlib.sha256(f.read()).hexdigest()}  {os.path.relpath(made, ROOT)}")


def main():
    wanted = sys.argv[1:] or ["windows", "linux"]
    with open(os.path.join(ROOT, "port", "CMakeLists.txt")) as f:
        version = re.search(r"project\(bulkslash VERSION ([0-9.]+)", f.read()).group(1)
    os.makedirs(OUT, exist_ok=True)
    for system in wanted:
        print(system)
        if system.startswith("android"):
            android_sources() if system == "android-sources" else android(version, system == "android-unsigned")
            continue
        program = {"windows": windows, "linux": linux}[system]()
        with open(os.path.join(ROOT, "port", "README.txt")) as f:
            readme = f.read()
        folder = os.path.join(OUT, system + "-files", "BulkSlash")
        shutil.rmtree(folder, ignore_errors=True)
        os.makedirs(folder)
        with open(os.path.join(folder, "README.txt"), "w", newline="\r\n" if system == "windows" else "\n") as f:
            f.write(readme)
        shutil.copy(os.path.join(ROOT, "COPYING"), os.path.join(folder, "LICENSE.txt"))
        shutil.copy(os.path.join(OUT, SDL, "LICENSE.txt"), os.path.join(folder, "SDL3-LICENSE.txt"))
        shutil.copy(program, os.path.join(folder, "bulkslash.exe" if system == "windows" else "bulkslash"))
        if system == "windows":
            shutil.copy(os.path.join(ROOT, "port", "licenses", "winpthreads.txt"), os.path.join(folder, "winpthreads-LICENSE.txt"))
            made = os.path.join(OUT, f"BulkSlash-v{version}-windows-x64.zip")
            with zipfile.ZipFile(made, "w", zipfile.ZIP_DEFLATED) as z:
                for name in sorted(os.listdir(folder)):
                    z.write(os.path.join(folder, name), "BulkSlash/" + name)
        else:                                   # a .zip would lose that it is a program
            made = os.path.join(OUT, f"BulkSlash-v{version}-linux-x86_64.tar.gz")

            def nobody(info):
                info.uid = info.gid = 0
                info.uname = info.gname = ""
                info.mode = 0o755 if info.isdir() or info.name.endswith("/bulkslash") else 0o644
                return info
            with tarfile.open(made, "w:gz") as t:
                t.add(folder, "BulkSlash", filter=nobody)
        say(made)


if __name__ == "__main__":
    main()
