"""Download only the pinned fMSX port from the user's reference repository."""

import hashlib
import json
import os
from pathlib import Path
import sys
import urllib.request

if "__file__" in globals():
    ROOT = Path(__file__).resolve().parent.parent
else:
    Import("env")
    ROOT = Path(env["PROJECT_DIR"])
COMMIT = "697b91f081fcffe3754046883292fe05f94863b7"
BASE = "software/esp32_s3_msx/"
API = "https://api.github.com/repos/cristianoag/esp32_clones/git/trees/" + COMMIT
RAW = "https://raw.githubusercontent.com/cristianoag/esp32_clones/" + COMMIT + "/"
STATE = ROOT / ".reference-state.json"
FILES = {
    "src/MsxCore.cpp": "src/MsxCore.cpp",
    "src/MsxCore.h": "src/MsxCore.h",
    "src/MsxMappers.h": "src/MsxMappers.h",
    "src/MsxAudioProfiles.cpp": "src/MsxAudioProfiles.cpp",
    "src/MsxAudioProfiles.h": "src/MsxAudioProfiles.h",
    "src/MsxPlatform.h": "src/MsxPlatform.h",
}


def digest(data):
    return hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()


def get(url):
    request = urllib.request.Request(url, headers={"User-Agent": "msx-pocket-build"})
    token = os.environ.get("GITHUB_TOKEN")
    if token and url.startswith("https://api.github.com/"):
        request.add_header("Authorization", "Bearer " + token)
    with urllib.request.urlopen(request, timeout=45) as response:
        return response.read()


def fetch():
    selected = dict(FILES)
    if STATE.exists():
        saved = json.loads(STATE.read_text())
        if saved.get("commit") == COMMIT and all(
            (ROOT / name).is_file() and digest((ROOT / name).read_bytes()) == sha
            for name, sha in saved.get("files", {}).items()
        ) and len(saved.get("files", {})) > 40:
            return
    tree = json.loads(get(API + "?recursive=1"))
    if tree.get("truncated"):
        raise RuntimeError("Reference tree was truncated; cannot verify dependency")
    for item in tree["tree"]:
        if item["type"] != "blob" or not item["path"].startswith(BASE + "lib/fmsx/"):
            continue
        relative = item["path"][len(BASE):]
        parts = relative.split("/")
        if (len(parts) == 3 and parts[2] in {"Esp32Port.h", "FramePacer.h", "WorkProfile.h",
                                               "library.json", "README.md"}) or (
            len(parts) == 4 and parts[2] in {"fMSX", "EMULib", "Z80", "MapperDatabase"}
            and (parts[3].endswith((".c", ".h")) or parts[3].endswith((".md", ".txt")))
        ):
            selected[relative] = "lib/" + "/".join(parts[1:])
    hashes = {item["path"][len(BASE):]: item["sha"] for item in tree["tree"]
              if item["type"] == "blob" and item["path"].startswith(BASE)}
    verified = {}
    for relative, destination in sorted(selected.items()):
        if relative not in hashes:
            raise RuntimeError("Missing pinned reference file: " + relative)
        target = ROOT / destination
        if target.is_file() and digest(target.read_bytes()) == hashes[relative]:
            verified[destination] = hashes[relative]
            continue
        data = get(RAW + BASE + relative)
        if digest(data) != hashes[relative]:
            raise RuntimeError("Reference checksum mismatch: " + relative)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        verified[destination] = hashes[relative]
    STATE.write_text(json.dumps({"commit": COMMIT, "files": verified}, indent=2) + "\n")


if __name__ == "__main__":
    try:
        fetch()
    except (OSError, RuntimeError, ValueError) as error:
        print("Reference dependency: " + str(error), file=sys.stderr)
        sys.exit(1)
else:
    fetch()

if "env" in globals():
    # Keep local directories (and the user name) out of distributed binaries.
    for variable, label in (("PROJECT_CORE_DIR", "platformio"), ("PROJECT_DIR", "software")):
        path = env.subst("$" + variable)
        for prefix in {path, path.replace("\\", "/")}:
            env.Append(CCFLAGS=["-ffile-prefix-map=%s=%s" % (prefix, label)])
