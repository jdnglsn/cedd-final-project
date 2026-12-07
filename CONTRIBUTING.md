# Contributing to CEDD

CEDD is an ESP32 and MPU6050 Bluetooth air mouse. Start with the hardware and
Wokwi instructions in [README.md](README.md).

## Set up your workspace

```sh
git clone --branch dev https://github.com/jdnglsn/cedd-final-project.git
cd cedd-final-project
git status
```

Open `CEDD/CEDD.ino` in Arduino IDE. Use ESP32 Dev Module, Espressif core
2.0.17, T-vK ESP32 BLE Mouse v0.3.1, and the Adafruit MPU6050, Unified Sensor,
and BusIO libraries. Record your installed Adafruit versions in a PR when
reporting compilation or hardware results. The Wokwi dependencies are in
`CEDD/libraries.txt`.

## Coordinate work

Open an issue describing the change or take an existing issue. Leave a comment
when you start so teammates can avoid editing the same area simultaneously.
Keep commits focused and use the Conventional Commits examples in the README.

The current project workflow commits changes to `dev` first. Before starting,
pull the latest changes while your working tree is clean.

```sh
git switch dev
git pull --ff-only origin dev
# Make and inspect your change.
git diff
git diff --check
git add <specific-files>
git commit -m "fix(input): correct button handling"
git pull --rebase origin dev
git push origin dev
```

If a rebase conflicts, resolve the reported files and run `git rebase --continue`,
or use `git rebase --abort` to return to the starting state. Ask the teammate
responsible for overlapping work when the intended behavior is unclear.

Contributors without write access can fork the repository, base their work on
upstream `dev`, and open a pull request targeting `dev`. Maintainers integrate
the contribution there before promoting it to `main`.

## Validate your changes

- Compile hardware mode with `CEDD_SIMULATION` set to `0` for firmware changes.
- Compile and exercise simulation mode with it set to `1` for input changes.
- Restore the repository's hardware default, `0`, before committing firmware.
- Use [the hardware checklist](docs/HARDWARE_TESTING.md) when hardware is available.
- Report results and untested items accurately in the PR template.

Keep generated files, credentials, and local settings out of commits. Keep the
sketch inside `CEDD/`. Document changes to pins, axes, dependencies, or startup
behavior in the README.

## Review and integration

Open a `dev` to `main` PR when a set of changes is ready for integration.
Fill in the PR template, link related issues, and include board, core, and
library versions with test evidence. Ask a teammate to review the diff.
The protected `main` branch requires PRs. Review approval and completed
checkboxes are currently a team practice rather than an automated merge gate.

Repository owners can invite teammates through GitHub repository Settings,
Collaborators. Contributor access must be granted by the owner.
