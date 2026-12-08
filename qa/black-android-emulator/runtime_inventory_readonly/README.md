# Runtime inventory — independent read-only diagnostic after Batch 212

Batch 212 remains failed before guest admission. The archive and five caller-retention fixtures passed in run 48092221972, job 147568641460; 255 archive mutations were rejected. Do not rerun that workflow.

This diagnostic uses a new stock ubuntu-24.04 hosted runner. It observes only dpkg status for libpulse0:amd64, the existing apt policy cache (no cache refresh, no persistent pkgcache generation), exact SONAME entries from ldconfig -p, the standard Android SDK package revision and bounded ELF header/direct DT_NEEDED metadata via readelf when present, and /dev/kvm character-device and access predicates without opening it. No package installation, sudo, permission modification, emulator executable invocation, AVD, Android app, or network probe. Raw command output and SDK paths are not retained in the aggregate.

The command exit codes and missing/unknown fields must remain distinct. Package policy is a local-cache observation, not repository availability at the time of the failed run. Cache entries and direct dependency declarations are not actual loader resolution. KVM access predicates are not acceleration admission. SDK metadata is not a runtime version. Missing SDK files on a fresh host are not evidence of a broken installed SDK. Fresh runner observations cannot establish the historical failure cause or acceptance of mix, ARM64, game or phones.

Local parser-only test: `python3 inventory.py --self-test`. Actual observation requires the exact hosted lab branch. Read exact CI before any result claim; no runtime repeat or permission escalation.
