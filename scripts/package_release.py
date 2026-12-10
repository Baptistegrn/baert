import shutil
import sys
from contextlib import contextmanager
from pathlib import Path

ARTIFACTS_DIR = Path("artifacts")
OUTPUT_DIR = Path("release-assets")
STAGE_DIR = Path("staging")

# where android app shema is
ANDROID_SRC_DIR = Path("android-project")

# assets of the game
GAME_ASSETS_DIR = Path("game/assets")

#game name
PREFIX = "ShadowWizardMoneyGangShowdown"

STANDARD_PLATFORMS = [
    "linux-x64",
    "linux-arm64",
    "macos-x64",
    "macos-arm64",
    "windows-x64",
    "windows-arm64",
    "ios-arm64",
    # uncomment this if wasm build work
    #"wasm",
]

ANDROID_ABIS = ["armeabi-v7a", "arm64-v8a", "x86", "x86_64"]
IGNORED_SUFFIXES = {".lib", ".exp", ".pdb", ".a", ".ilk", ".obj", ".o", ".cmake", ".txt", ".json", ".ninja"}
IGNORED_NAMES = {"Makefile"}
IGNORED_DIRS = {"CMakeFiles"}

@contextmanager
def log_group(title: str):
    print(f"::group::{title}")
    try:
        yield
    finally:
        print("::endgroup::")


def is_valid_binary(file: Path, suffix: str | None = None) -> bool:
    if (
        not file.is_file()
        or file.name in IGNORED_NAMES
        or any(part in IGNORED_DIRS for part in file.parts)
    ):
        return False
    return file.suffix == suffix if suffix else file.suffix not in IGNORED_SUFFIXES


def copy_tree(src: Path, dst: Path) -> None:
    if src.is_dir():
        shutil.copytree(src, dst, dirs_exist_ok=True, copy_function=shutil.copy2)


def copy_artifacts(src_dir: Path, dst_dir: Path, suffix: str | None = None) -> None:
    if not src_dir.is_dir():
        return
    dst_dir.mkdir(parents=True, exist_ok=True)
    for file in src_dir.rglob("*"):
        if is_valid_binary(file, suffix):
            shutil.copy2(file, dst_dir / file.name)


def prepare_standard(platform: str) -> None:
    with log_group(f"Staging {platform}"):
        copy_artifacts(ARTIFACTS_DIR / f"{PREFIX}-{platform}", STAGE_DIR / platform)


def prepare_android() -> None:
    with log_group("Staging android"):
        android_dst = STAGE_DIR / "android"
        copy_tree(ANDROID_SRC_DIR, android_dst)
        copy_tree(GAME_ASSETS_DIR, android_dst / "app/src/main/assets")

        for abi in ANDROID_ABIS:
            copy_artifacts(
                ARTIFACTS_DIR / f"{PREFIX}-android-{abi}",
                android_dst / "app/src/main/jniLibs" / abi,
                suffix=".so",
                )


def main() -> None:
    version = sys.argv[1].lstrip("v")
    OUTPUT_DIR.mkdir(exist_ok=True)
    STAGE_DIR.mkdir(exist_ok=True)

    for platform in STANDARD_PLATFORMS:
        prepare_standard(platform)

    prepare_android()

    with log_group("Creating global release archive"):
        archive = OUTPUT_DIR / f"{PREFIX}-{version}"
        shutil.make_archive(str(archive), "zip", root_dir=STAGE_DIR)


if __name__ == "__main__":
    main()