# Packaging & distribution plan

> Living plan doc. Update the checklists as things change; do not rewrite
> history — mark tasks done with the commit/PR that closed them, and move
> superseded findings to a dated note instead of deleting them.
> Status: **open** (in progress).

**Goal:** distribute the driver through every Arch/Fedora channel that is
realistic for an out-of-tree DKMS driver, with one signing key, one
release process, and a maintenance load a single maintainer can carry.

**Last updated:** 2027-01-01 (PR #180 head `0b139dd`, review fixes).

---

## Findings (as of 2027-01-01)

### pacman has no central registry

- `pacman` only looks at repositories listed in the user's
  `/etc/pacman.conf`. There is no server-side registration; "registering"
  a third-party repo means the user adds a `Server =` entry and trusts
  the signing key once.
- Our binary repo is hosted on GitHub Pages at
  `https://ronnyf.github.io/AIC8800-Linux-Driver/x86_64/`, rebuilt and
  signed by `.github/workflows/pacman-repo.yml` on every tag. It works
  today; it is undiscoverable unless a user reads the README.

### DKMS packages *are* allowed in `extra`

- Earlier assumption corrected: `extra` contains `broadcom-wl-dkms`,
  `virtualbox-host-dkms`, `v4l2loopback-dkms`, `nvidia-open-dkms`,
  `bcachefs-dkms`, etc. Policy does not block this driver.
- There is no submission form. Official packages are built by Package
  Maintainers (formerly TUs) on Arch infrastructure. The realistic
  route is: **AUR first → votes/popularity → a Package Maintainer
  adopts it**. The decisive factor is a maintainer who wants the
  package, not votes alone.
- Becoming a Package Maintainer requires an application, a history of
  quality AUR packages, and community involvement — months, not days.
- Promotion requires the PKGBUILD to meet the
  [DKMS package guidelines](https://manual.archlinux.page/package-guidelines/dkms/):
  `-dkms` name, `depends=('dkms')`, source under
  `/usr/src/<name>-<version>`, no header packages in `depends`. Our
  PKGBUILD already conforms except possibly the `*-headers`
  `optdepends`, which a reviewer may flag as redundant (`dkms` already
  carries those as optional dependencies).

### Existing AUR `aic8800*` entries are not forks of ours

Checked 2027-01-01: none sources from `ronnyf/AIC8800-Linux-Driver`
and none is a GitHub fork of it. They are siblings descending from the
vendor driver (several pin vendor `6.4.3.0`):

| AUR package | Upstream | Maintainer |
|---|---|---|
| `aic8800-dkms` | BrosTrend `.deb` | fl.duriez |
| `aic8800-linux7-dkms` | `precomp666/aic8800-driver` | precomp |
| `aic8800-pcie-dkms` | `xoykor/aic8800-pcie` | xoykor |
| `aic8800d80-dkms` | `shenmintao/aic8800d80` | XNicON |
| `aic8800d80-pcie-dkms` | Ugreen driver zip | lulitao1997 |
| `aic8800d80-wifi-bt-git-dkms` | `shenmintao/aic8800d80` (bluetooth) | Davius |
| `aic8800fc-linux7-dkms` | `lzwjava/aic8000` | jamazi |
| `radxa-aic8800-usb-dkms` | Radxa `.deb` releases | inferno0230 |

Implication: no naming collision for `aic8800-fdrv-dkms`, and no one
else's package will be promoted *for* us — promotion, if it happens,
is ours to earn.

### Signing: one keypair, one passphrase

- Single GPG keypair signs everything GPG-signed: pacman repo database
  and packages, PPA source uploads. Fingerprint
  `8C8C4BA084CF93285D839396CAB94EF85B5B83E7`
  (`Ronny Falk <ronnyf@icloud.com>`, **no expiry**). Public key:
  `aic8800-key.asc`. Private key: `~/src/launchpad-ppa-key.asc` +
  repo secrets `GPG_PRIVATE_KEY` / `GPG_PASSPHRASE`.
- The old pacman key (`959B98E2…`, retired before its 2028-12-26
  expiry) is no longer used; the README tells existing users to
  delete and re-import.
- AUR needs an SSH key; COPR needs a `COPR_CONFIG` secret.
- Release assets (pacman package, `.deb`, RPM) build from the
  release tarball, and the PPA source package is that tarball
  renamed as `.orig.tar.gz`, so all of them ship the same source.

---

## Done

- [x] pacman binary repo on GitHub Pages, signed, smoke-tested
      (`pacman-repo.yml`, `scripts/test-pacman-repo.sh`)
- [x] `.deb` attached to every release (`release.yml` `deb` job,
      `debian/` via `dpkg-buildpackage`)
- [x] PPA source uploads deployed and verified
      (`ppa-source.yml`, `debian/`)
- [ ] AUR publish workflow prepared and gated on
      `AUR_SSH_PRIVATE_KEY` (`aur.yml`, `scripts/publish-aur.sh`,
      `scripts/test-aur.sh`) — PR #180; first real push pending
      AUR signups reopening
- [ ] Fedora RPM workflow prepared (`aic8800-fdrv-dkms.spec`,
      `scripts/build-rpm.sh`, `test-rpm.yml`) and COPR upload gated
      on `COPR_CONFIG` (`copr.yml`) — PR #180; first real build
      pending a tag
- [x] Signing unified on one keypair; `GPG_PRIVATE_KEY` /
      `GPG_PASSPHRASE` repo secrets set — PR #180

## Pending (external blocker / awaiting event)

- [ ] PR #180 merged — ready signal posted for head `9aac263`
- [ ] AUR account signups reopen → register account, add SSH key,
      set `AUR_SSH_PRIVATE_KEY`, dispatch `aur.yml` for the latest tag
- [ ] First tag after merge: verify Fedora RPM build in CI and the
      pacman repo re-signed with the unified key; then delete legacy
      `REPO_SIGNING_*` / `DEBIAN_GPG_*` environment secrets
- [ ] COPR account → set `COPR_CONFIG` (optional repo variables
      `COPR_USERNAME` / `COPR_PROJECT`); dispatch `copr.yml` for
      the latest tag
- [ ] Re-check this doc after each release: are all channels green?

## Open (decisions / work)

- [ ] Decide whether to drop the `*-headers` `optdepends` from
      `PKGBUILD` for DKMS-guideline strictness (trade-off: less help
      for first-time users vs cleaner promotion prospects)
- [ ] Once on the AUR: keep it updated every release, answer comments,
      never leave it flagged out-of-date; watch votes/popularity
- [ ] Ask about `extra` promotion only after sustained AUR presence —
      post on `aur-general` / AUR forums; do not expect a decision
- [ ] Decide whether to apply to become a Package Maintainer
      (long-term, months; only if `extra` promotion matters more than
      the current channels)
- [ ] Evaluate CachyOS' own repo only if Arch `extra` promotion fails
      and there is concrete demand — they sync Arch `extra`, so they
      are not a shortcut around it

---

## Long-term maintenance plan

### Per release (one tag, everything fans out)

1. Push `v<version>`; `release.yml` builds pacman pkg, `.deb`, RPM,
   publishes the Pages repo, and pushes AUR/COPR when their secrets
   exist. Check Launchpad mail for rejections — `dput` exits 0
   even when Launchpad refuses an upload by email.
2. Confirm the release job and `publish-repo` are green; spot-check
   the pacman repo URL serves the new `.db.sig`.
3. If a channel is gated (no secret yet), record it in this doc under
   Pending — do not hand-build around the workflow.
4. Version scheme: baseline `6.4.K.M`, `N` fork release within it
   (see AGENTS.md "Versioning"). Never tag below the latest release.

### Per kernel

- DKMS rebuilds on kernel install; no per-kernel work unless a build
  breaks. Then: fix the compat guard, add a test per AGENTS.md
  "Testing", and verify with the hardware cycle policy (one
  plug/unplug/`rmmod` run per distinct driver stack).
- Watch Arch `linux` / `linux-lts` and CachyOS kernel bumps in CI
  (`build.yml`); a new cfg80211 signature is the usual breakage.

### Signing key

- No expiry to chase. Rotation only if the key is compromised or the
  identity changes: re-export `aic8800-key.asc`, set
  `GPG_PRIVATE_KEY` / `GPG_PASSPHRASE`, update the fingerprint in
  `README.md`, announce in release notes. Pacman users must delete
  the old key and re-import; Launchpad users re-upload the key.
- Never commit the private key; `~/src/launchpad-ppa-key.asc` is the
  only local copy besides the GitHub secret.

### AUR (once published)

- The AUR push is automatic per tag. Maintenance = responding to
  comments and fixing anything the AUR flags; if the push ever fails,
  dispatch `aur.yml` manually with the tag — it is idempotent.
- Promotion to `extra` is a bonus, not a dependency. The Pages repo
  and AUR both keep working regardless.

### When to stop

- If a channel's maintenance cost exceeds its users (e.g. COPR
  chroots churn with no installs), drop the channel deliberately:
  remove the job, note it here, and keep the other channels green.
  Never let a gated job fail a release — gates must notice-and-skip.
