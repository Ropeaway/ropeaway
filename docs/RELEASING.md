# Testing and releasing

Two GitHub Actions workflows guard `main` and the releases:

| Workflow | Runs on | What it does |
| --- | --- | --- |
| **CI** (`.github/workflows/ci.yml`) | every PR, every push to `main` | translations check, all JVM unit tests, the debug APK (Kotlin + native mGBA/rcheevos build), `ui-preview`'s tab-switch `stress` budgets (which compile it) and docs search check; no screen render (`make preview` locally) |
| **Release (Windows, Linux, Android)** (`.github/workflows/release-all.yml`) | by hand on `main` (`make release`) | checks `VERSION` is new and has WHAT'S NEW notes, then builds the Windows and Linux zips (`desktop-release.yml`) and the APK (`release.yml`: CI again on that commit unless CI already passed on the very same files, the ROM-backed tests on your ROM runner, the signed arm64 APK, the signing key check, native symbols to Crashlytics), and only when every platform built publishes `ropeaway-v<version>` (zips) and `android-v<version>` (APK) together. Publishing starts nothing else: run the **Website** workflow for the tag by hand |

`make check` runs the same thing as CI locally. For the everyday loop, `make test-quick` (about a minute) runs the
unit tests without the Paparazzi renders and `BestEffortTest`, its forks side by side; `make test-quick
T='*MoneyTest'` runs one class.

## Day to day: releasing a version

The Android app and the Windows / Linux program share **one version number** and are released together. The number
is the `VERSION` file at the root of the repo: the app's `versionName` is read from it (and `versionCode` is made from
it: `x.y.z` gives `x*1000000 + y*10000 + z*100`), and the release workflow tags both apps with it.

```bash
git checkout main && git pull
make bump V=next          # VERSION = the next version (feat: minor, fix / perf: patch, since the last release)
                          # + a WHAT'S NEW draft in app/.../companion/WhatsNew.kt: trim it to the highlights
git switch -c tanjid/chore/version-0.4.0 && git commit -am "chore: version 0.4.0"   # a PR, like any change
make release              # after the PR merged: runs "Release (Windows, Linux, Android)" on main
```

Then follow the run in the repo's Actions tab. If the `release` environment asks for an approval, its Android job
waits for you: **Review deployments → release → Approve**. When every job is green, two releases are up, made from the
same commit:

- `ropeaway-v0.4.0`: `Ropeaway-0.4.0-windows-x86_64.zip`, `Ropeaway-0.4.0-linux-x86_64.zip` and `SHA256SUMS.txt`, a
  pre-release (the desktop updater reads those).
- `android-v0.4.0`: `Ropeaway-0.4.0.apk`, a full release, which the in-app updater offers.

If any platform fails to build, neither is published: fix it on `main` and run the workflow again (the version stays
the same, since nothing was tagged).

Each release's notes are for the people reading them (`scripts/release_notes.py`):

- `ropeaway-v` (Windows, Linux): the `feat`, `fix` and `perf` commits since the last `ropeaway-v` tag, then the full
  **What plays where** section. A commit title ending in `(Android)` is left out, and so is one ending in `(dev)`
  (a fix that only matters to the build or the tests).
- `android-v` (what the app's update box shows): that version's WHAT'S NEW lines from `WhatsNew.kt`, then an **On
  Android** section with just Android's lines of the table, and a pointer to the other release. The `make bump` draft
  already skips commits tagged `(Windows)`, `(Linux)`, `(desktop)` or `(dev)`.

Tag a commit title at its end, before the PR number: `(Android)`, `(Windows)`, `(Linux)`, `(desktop)` or `(dev)`.
No tag, or "on both apps", means everyone; two tags keep it for both. `scripts/release_support.py` writes the table's
sections from README's **Platforms** table, so that table is the one place to change: a PR that changes what plays
where (a console on a platform, a beta checked on a device, Linux tested) updates it in the same PR, and the next
release says so. `python3 scripts/release_support.py --check` (in `scripts/ci-local.sh quick` and the release's plan
job) fails when the table no longer reads, and `python3 -I scripts/test_release_notes.py` checks the filters.

- Releases are immutable once published: a broken APK can't be swapped, nor a file added,
  only followed by a new version.
- A version with a suffix (`0.4.0-rc.1`) goes out as a **pre-release** on both, which the
  Android updater skips. Use that for test builds.
- Without Actions: build the zips and the APK from the same commit and `VERSION` by hand and create both releases
  (see the project notes, "Releases"). `make release-local` does the APK's part as a draft.

## arm64 only

The release APK carries arm64 native code only (the Thor, the Retroid Pocket, phones and tablets from about 2017 on).
It used to add 32-bit ARM (`-Ppokedaisy.armv7=true`, for a device running a 32-bit Android such as a Galaxy Tab A
SM-T510), which roughly doubled the native build and pushed a release run past 45 minutes; the owner dropped it on
2026-12-11. The flag still builds it by hand. The release job's emulator cores go through ccache, warmed on main by
`android-cache.yml` (weekly, or run it by hand after a big change to the cores).

## One-time setup

### 1. Make the PR checks required

The CI workflow runs on every PR, but GitHub only blocks merging once the checks are
required. Run CI once first (open any PR) so the check names exist, then:

1. **Settings → Rules → Rulesets → New ruleset → New branch ruleset**.
2. Name it `main`, set Enforcement to **Active**, and under Target branches add the
   **default branch**.
3. Turn on:
   - **Require a pull request before merging**.
   - **Require status checks to pass**, then add `Unit tests + debug build` and
     `UI preview + stress`. Also tick **Require branches to be up to date**.
   - **Block force pushes**.
4. Optional: add yourself under **Bypass list** if you want to push small fixes
   straight to `main`.

Protect the release tags too, so only you can trigger a release:

- **New tag ruleset**, target `v*`, with **Restrict creations**, **Restrict updates**
  and **Restrict deletions** on, and yourself in the bypass list.

Fork PRs: in **Settings → Actions → General**, set "Approval for running fork pull
request workflows" to **Require approval for all external contributors**.

### Collaborators with write access

A repo owned by a personal account has one collaborator level: write. Write lets
someone push branches, tags and releases and run any workflow, so these are set up
(2026-10-25) to leave them only branches and PRs that you approve:

| Rule | What it stops |
| --- | --- |
| Ruleset **Review before merge (main, dev)**: a PR with 1 approval, the code owner's (`.github/CODEOWNERS`: you), approvals dropped on a new push, the last pusher can't approve | merging, or pushing to `main` / `dev`, without you |
| Tag ruleset **Only the owner makes tags**: every tag, create / update / delete restricted | starting a release (`v*`), or a release on a new tag of any name |
| `release` environment: `v*` tags only, **you as required reviewer** | the signing key and `google-services.json` reaching anything but your release. Each release waits for one click (the run's **Review deployments**) |
| `website` environment: `v*` tags only, holding `FIREBASE_SERVICE_ACCOUNT_POKEDAISY` | a workflow on a pushed branch reading the Firebase key (a repo-level secret would reach it). So there are no PR preview channels |
| **Immutable releases** (Settings → General → Releases) | anyone changing or deleting a published release's APK or tag. Only releases published after it was turned on |
| The ROM runner's job check (section 3) | a pushed branch's workflow running on your Mac |

You bypass both rulesets (the repository admin role), so pushing to `dev` and
`make release` work as before. A collaborator can still push their own branches, run CI
on them, and triage issues and PRs.

The Firebase key moves into the `website` environment once by hand (a secret can't be
read back, so make a new key: Firebase console → Project settings → Service accounts →
Generate new private key):

```bash
gh secret set FIREBASE_SERVICE_ACCOUNT_POKEDAISY --env website < ~/Downloads/pokedaisy-firebase-key.json
gh secret delete FIREBASE_SERVICE_ACCOUNT_POKEDAISY      # the repo-level copy
rm ~/Downloads/pokedaisy-firebase-key.json
```

Then delete the old key in Google Cloud (IAM → Service accounts → the Firebase
service account → Keys).

### 2. The `release` environment: signing key and Firebase config

The release job reads its secrets from an environment called `release`:

1. Go to **Settings → Environments → New environment**, and name it `release`.
2. Under **Deployment branches and tags**, choose "Selected", then add the tag rule `v*`.
3. Add yourself as a **Required reviewer**. Each release then waits for your click
   before the key is used (on since 2026-10-25, see "Collaborators with write access").

Add these **environment secrets**. With the GitHub CLI, from the repo folder on your
Mac:

```bash
base64 -i ~/.android/pokedaisey-release.jks | gh secret set KEYSTORE_BASE64 --env release
gh secret set KEYSTORE_PASSWORD --env release     # paste storePassword from keystore.properties
gh secret set KEY_ALIAS --env release --body pokedaisey
gh secret set KEY_PASSWORD --env release          # paste keyPassword
gh secret set GOOGLE_SERVICES_JSON --env release < app/google-services.json
gh secret set SCREENSCRAPER_DEV_ID --env release        # ScreenScraper developer login
gh secret set SCREENSCRAPER_DEV_PASSWORD --env release
```

| Secret | What it is |
| --- | --- |
| `KEYSTORE_BASE64` | the release keystore (`~/.android/pokedaisey-release.jks`), base64 |
| `KEYSTORE_PASSWORD` / `KEY_PASSWORD` | the two passwords from your `keystore.properties` |
| `KEY_ALIAS` | `pokedaisey` (the key predates the rename) |
| `GOOGLE_SERVICES_JSON` | the Firebase project's `google-services.json` (crash reports). Optional: without it the release builds without crash reporting |
| `SCREENSCRAPER_DEV_ID` / `SCREENSCRAPER_DEV_PASSWORD` | the app's ScreenScraper developer account (asked for on screenscraper.fr's forum), sent with every API call next to the player's own login. Locally: `screenscraper.devId` / `screenscraper.devPassword` in `local.properties`. Optional for the build, but without them ScreenScraper may refuse the app |

Also add one **repository variable**, so a release signed with any other key fails
instead of stranding users. **Every release must use the same key**, or the in-app
update won't install.

```bash
keytool -list -v -keystore ~/.android/pokedaisey-release.jks -alias pokedaisey | grep SHA256
gh variable set RELEASE_CERT_SHA256 --body "AB:CD:…"   # the SHA256 line's value
```

Keep a backup of the keystore outside the repo and outside GitHub. A secret can't be
read back, only replaced.

### 3. The ROM runner: full testing before a release

Many unit tests read real ROMs: ROM art, the trainer card, region maps, guides,
Pokédexes and the hacks' tables. ROMs can't be in this public repo, and they
shouldn't go to GitHub's machines either. So those tests skip themselves on CI
(`Assume`), and the release runs them on **your Mac**, as a self-hosted runner that
already has your ROMs.

What it needs:

- **ROMs only.** No save files: the saves and memory dumps the tests use are already
  committed as fixtures (`app/src/test/resources/fixtures/`). No decomp builds either:
  only the generator scripts and `ui-preview` use `$DECOMPS`, not the tests.
- Your ROMs, named the way the tests expect. The tests read
  `~/Downloads/Game ROMs & Emulation/gba/` on your Mac by default (every language's GBA carts), and from beside it `gbc/`
  and `nds/`, so point
  `POKEDAISY_ROM_DIR` at the `gba/` folder of that same layout.
  Any test whose ROM isn't there still skips rather than fails. Check which ones ran
  with `make test-roms ROM_DIR=<folder>` and the report at
  `app/build/reports/tests/testDebugUnitTest/index.html`.

Set it up once:

1. Go to **Settings → Actions → Runners → New self-hosted runner → macOS**, and follow
   the download / `./config.sh` steps it shows.
   - When `config.sh` asks for labels, add `pokedaisy-roms`.
   - Install it somewhere outside this repo, e.g. `~/actions-runner`.
2. In the runner's folder, create `.env` with what the build needs:
   ```
   POKEDAISY_ROM_DIR=/Users/<you>/Downloads/Game ROMs & Emulation/gba
   ANDROID_HOME=/Users/<you>/Library/Android/sdk
   JAVA_HOME=/Library/Java/JavaVirtualMachines/<jdk-17>/Contents/Home
   ```
3. Install the job check, so the runner only takes your releases (anyone with write
   access could otherwise push a branch whose workflow asks for this runner):
   ```bash
   cp scripts/runner_job_check.sh ~/actions-runner/job_check.sh
   chmod +x ~/actions-runner/job_check.sh
   echo "ACTIONS_RUNNER_HOOK_JOB_STARTED=$HOME/actions-runner/job_check.sh" >> ~/actions-runner/.env
   ```
   It fails any job that isn't the Release workflow on a `v*` tag you pushed. Restart the
   runner after changing `.env`.
4. Turn the job on: `gh variable set ROM_RUNNER --body true`.
   - Until you do, releases skip the ROM tests, and the release notes say so.
   - Once it's on, a release **waits** for the runner, so it must be online.

**Security:** a self-hosted runner on a public repo runs whatever workflow reaches it.
This setup keeps that narrow:

- Only the Release workflow targets it, and only tags you can push trigger it (the
  tag ruleset above). The job check (step 3) refuses anything else that asks for it.
- CI never uses it. Fork PRs need your approval to run anything (step 1).
- Simplest of all: don't run it as a service. Start it with `./run.sh` when you
  release, and stop it after (Ctrl+C). The ROM job waits in the queue until it's up.

### 4. Crash reports (Firebase Crashlytics)

- **On your Mac:** put the Firebase project's `google-services.json` in `app/`. It's
  gitignored. With it, release builds can send crash reports and `make symbols`
  uploads the native symbols.
- **Without it** (forks, PR builds), the app builds the same, with crash reports
  unavailable: the Settings row and the one-time ask don't show.
- **Collection is off by default.** The manifest turns it off, and only the player's yes
  turns it on: Settings > CRASH REPORTS, or the one-time ask in the Library on the
  third app open, at least 48 h after install. Turning it off drops any report not yet
  sent.
- **Native crashes** (mGBA, the JNI bridge) are reported through `crashlytics-ndk`. They
  only read as function names after `uploadCrashlyticsSymbolFileRelease`, which the
  Release workflow runs.
