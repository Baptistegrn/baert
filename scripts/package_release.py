import shutil
import sys
from contextlib import contextmanager
from pathlib import Path

#TODO : improve code of india

ARTIFACTS_DIR = Path("artifacts")
OUTPUT_DIR = Path("release-assets")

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
    "wasm",
]

ANDROID_ABIS = ["armeabi-v7a", "arm64-v8a", "x86", "x86_64"]
IGNORED_SUFFIXES = {".lib", ".exp", ".pdb", ".a", ".ilk", ".obj", ".o", ".cmake", ".txt", ".json", ".ninja"}
@contextmanager
def log_group(title: str):
    print(f"::group::{title}")
    try:
        yield
    finally:
        print("::endgroup::")

def is_valid_binary(file: Path, suffix: str | None = None) -> bool:
    if not file.is_file() or "CMakeFiles" in file.parts:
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


def prepare_standard(platform: str, stage_dir: Path) -> None:
    copy_artifacts(ARTIFACTS_DIR / f"{PREFIX}-{platform}", stage_dir)
def prepare_android(stage_dir: Path) -> None:
    android_dst = stage_dir / "android"
    copy_tree(ANDROID_SRC_DIR, android_dst)
    copy_tree(GAME_ASSETS_DIR, android_dst / "app/src/main/assets")

    for abi in ANDROID_ABIS:
        copy_artifacts(
            ARTIFACTS_DIR / f"{PREFIX}-android-{abi}",
            android_dst / "app/src/main/jniLibs" / abi,
            suffix=".so",
            )
def package_platform(platform: str, version: str, prepare_fn) -> None:
    with log_group(f"Packaging {platform}"):
        stage_dir = Path(f"staging_{platform}")
        stage_dir.mkdir(parents=True, exist_ok=True)

        prepare_fn(stage_dir)

        archive = OUTPUT_DIR / f"{PREFIX}-{platform}-{version}"
        shutil.make_archive(str(archive), "zip", root_dir=stage_dir)


def main() -> None:
    version = sys.argv[1].lstrip("v")
    OUTPUT_DIR.mkdir(exist_ok=True)

    for platform in STANDARD_PLATFORMS:
        package_platform(platform, version, lambda d, p=platform: prepare_standard(p, d))

    package_platform("android", version, prepare_android)


if __name__ == "__main__":
    main()