# Local APT resolver simulation — independent diagnosis

The fresh runner inventory in 48094079851 observed a local candidate for libpulse0:amd64, zero exact libpulse.so.0 loader cache entries, missing preinstalled emulator files, and no read/write access to KVM. Neither this nor the historical failed Batch 212 establishes an exact installation failure cause.

This separate stock ubuntu-24.04 x86_64 non-root job executes exactly one apt-get --simulate --no-download --no-install-recommends invocation for libpulse0:amd64, with locking disabled and persistent package-cache generation disabled. No apt update, network package retrieval, actual package installation, sudo, permission changes, SDK command, emulator execution or AVD. The bounded report records the command exit code, local resolver status, summary and action counts, exact target proposed action/version when present, or limited failure classification. It discards raw command output and names of other packages. Fifteen parser fixtures run without executing apt.

A local successful plan is not proof that package downloads, installation, loader resolution, KVM or shaders work. A failure is specific to this new host's local cache and cannot reconstruct the old runner. No automatic repair, install, retry or admission change follows. Do not run Batch 212 or Batch 121 again. Read exact CI evidence before claiming any result.
