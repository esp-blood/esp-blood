"""Check the ecosystem index alone or against local sibling Git clones."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
REPOS = ("esp-hal", "esp-pacs", "esp-idf", "esp-bsp", "demos")


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def index():
    lines = (ROOT / "versions.lock").read_text().splitlines()
    require(len(lines) == len(REPOS), "Expected exactly five dependency pins")
    pins = {}
    for repo, line in zip(REPOS, lines):
        require(re.fullmatch(repo + " [0-9a-f]{40}", line), f"Bad pin for {repo}")
        pins[repo] = line.split()[1]
    snippets = []
    for name in ("README.md", "README.zh_CN.md"):
        text = (ROOT / name).read_text()
        for repo in REPOS:
            require(f"(https://github.com/esp-blood/{repo})" in text, f"{name} lacks {repo}")
        for link in re.findall(r'\]\(([^)]+)\)|href="([^"]+)"', text):
            path = (link[0] or link[1]).partition("#")[0]
            if path and not path.startswith("https://"):
                require((ROOT / path).is_file(), f"Missing file {path} in {name}")
        snippets.append(re.findall(r"^```bash\n(.*?)^```", text, re.M | re.S))
    require(snippets[0] and snippets[0] == snippets[1], "Quick starts must match")
    for block in snippets[0]:
        subprocess.run(["bash", "-n"], text=True, input=block, check=True)
    return pins


def verify(workspace, pins):
    def git(repo, *args):
        return subprocess.check_output(
            ["git", "--no-replace-objects", "-C", workspace / repo, "cat-file", *args],
            env=dict(os.environ, GIT_NO_LAZY_FETCH="1", GIT_ALLOW_PROTOCOL=""))

    for repo, rev in pins.items():
        require(git(repo, "-t", rev) == b"commit\n", f"Expected {repo} commit {rev}")
    for repo, file, dep in (("esp-bsp", "sdk.rev", "esp-hal"),
                            ("demos", "sdk.rev", "esp-hal"),
                            ("demos", "bsp.rev", "esp-bsp"),
                            ("demos", "idf.rev", "esp-idf")):
        actual = git(repo, "blob", pins[repo] + ":" + file).decode()
        require(actual == pins[dep] + "\n", f"{repo}/{file} differs from {dep}")
    prefix = pins["esp-hal"] + ":esp-hal/esp32s3/pac."
    digest = sha256(git("esp-hal", "blob", prefix + "blood")).hexdigest()
    expected = f"esp-pacs {pins['esp-pacs']}\npac.blood {digest}\n"
    require(git("esp-hal", "blob", prefix + "lock").decode() == expected, "PAC lock mismatch")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--workspace", type=Path, help="parent of sibling checkouts")
    args = parser.parse_args()
    pins = index()
    print("Checked both guides and five revision formats")
    if args.workspace:
        verify(args.workspace.resolve(), pins)
        print("Checked dependency commits, consumer pins and register snapshot digest")
