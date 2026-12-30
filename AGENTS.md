# Agent guide

This checkout owns the ecosystem index and compatible revisions.
Begin with `git status --short --branch` and preserve unrelated edits.

## Scope and validation

Keep navigation, version metadata, project policy and the index checker here.
Maintain both language editions. Use host Blood 0.0.27, Bash and the pinned
`esp` command from [esp-tools](https://github.com/esp-blood/esp-tools) on `PATH`.
From the index root, run `esp run .github/check`. Before changing the release
lock, run `esp run .github/check --workspace ..` with all six sibling Git
checkouts available locally. Check that the pinned SDK's `tools.rev`
agrees with the `esp-tools` entry.

## Work in small verified steps

Follow the [pstack feature playbook](https://github.com/cursor/plugins/blob/af458a9b16b38f5777f6961c27cd628910380dfa/pstack/skills/poteto-mode/playbooks/feature.md)
within the owner's authorization.

1. Write the acceptance check first. Identify prerequisites, independent tasks,
   shared writes, and the smallest change each reviewer can verify.
2. Separate navigation, dependency, documentation and policy changes. Assign a
   single owner to shared build configuration and dependency locks.
3. Run the smallest relevant checks. Review the actual product of each stage.
   Record design decisions and their evidence in `docs/decisions.tsv`.
4. Review staged changes. Use the [commit rules](CONTRIBUTING.md). Use English
   for all commit messages, source, and engineering documents. Keep the two
   README files in sync. Only commit authorized work.
5. Stop at local review while private. Never push, post an issue, open a public
   PR, change visibility, or publish without explicit authorization.

Keep private logs, toolchains, binaries and device identifiers out of Git.
Separate host, build, emulation and physical observations. Device operations
need explicit current authorization and a confirmed target and interface.
Never erase by default. Follow the [private terms](LICENSE.md).
