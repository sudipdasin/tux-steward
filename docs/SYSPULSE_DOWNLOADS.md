# SysPulse 3.2.0-beta.1 testing downloads

[Open the published native beta](https://github.com/sudipdasin/tux-steward/releases/tag/v3.2.0-beta.1). The exact same amd64 DEB passed actual rc.2 upgrades, installed-byte comparison, configuration preservation, desktop-entry launch in real XFCE sessions, removal and reinstallation on Ubuntu 22.04 and Ubuntu 24.04 userspace VMs. This remains a beta; physical Mint 22.3 hardware and Wayland are unverified.

All six public asset filenames, byte sizes and server SHA256 digests, the canonical checksums and the exact source tag were independently verified inside the real Ubuntu 24.04 VM after explicit owner approval. See [executed validation](NATIVE_DIAGNOSTICS_VALIDATION_20261130.md) and [publication receipt](releases/3.2.0-beta.1.json).

| Filename | Contents |
| --- | --- |
| `syspulse-3.2.0-beta.1-x86_64-ubuntu-22.04.deb` | Native SysPulse, fixed diagnostic helper and three compatibility applications |
| `syspulse-3.2.0-beta.1-x86_64-ubuntu-22.04.zip` | Native executable install tree using compatible system libraries |
| `syspulse-3.2.0-beta.1-x86_64-ubuntu-22.04.tar.gz` | The same executable bytes and install tree as TGZ |
| `syspulse-3.2.0-beta.1-source.tar.gz` | Exact corresponding application source, development/test tools and build documentation |
| `syspulse-3.2.0-beta.1-verification.zip` | Actual isolated-VM receipts, corrected earlier test-fixture failures, screenshots and scope limits |
| `SHA256SUMS` | Canonical SHA256 digests for the five payload files above |

The application packages contain five native ELF executables and no Python or shell runtime payloads. The source archive includes separate development/testing tooling. The Ubuntu 22.04 filename identifies the build ABI; the same DEB was also tested on Ubuntu 24.04 userspace. These native packages use system Qt/libc and do not bundle those runtimes.

## Verify and install

Download the DEB and `SHA256SUMS` from the same release into one directory, then run:

```sh
sha256sum --ignore-missing -c SHA256SUMS
sudo apt install ./syspulse-3.2.0-beta.1-x86_64-ubuntu-22.04.deb
```

The DEB must report `OK` before installation. Open SysPulse from the desktop menu as your normal user, or run `syspulse`. Packages preserve personal settings, reports and recovery data on removal. Disable an enabled diagnostic timer before uninstalling. The existing release checker is manual; signed automatic update distribution and installation remain separate work.

The guests used an emulated Debian 6.12 kernel, not stock Ubuntu kernels or the owner's Intel i3/4-GiB machine. Physical disks/USB devices, full owner desktop/password authorization and Wayland remain unverified. Settings-changing catalog tools stay Experimental; read-only checks retain actual permission-limited or unsupported results.

## Historical downloads

[3.1.0-rc.2](https://github.com/sudipdasin/tux-steward/releases/tag/v3.1.0-rc.2) and [3.0.0-alpha.3](https://github.com/sudipdasin/tux-steward/releases/tag/v3.0.0-alpha.3) remain immutable earlier Ubuntu native builds. Debian-13-only alpha.1 packages must not be installed as Mint/Ubuntu packages. Do not mix files or checksums from different releases.
