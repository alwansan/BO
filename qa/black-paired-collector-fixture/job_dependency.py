"""Owner-authorized, one-shot libpulse0 preflight for THIS disposable job only.

Does not change the pinned QA helper or its authorization guard. Uses Ubuntu's
normal authenticated package sources; no source/policy edits or other repair.
"""
import os
import platform
import subprocess

WORKFLOW_REF = ("alwansan/BO/.github/workflows/black-coop-paired-collector-fixture.yml"
                "@refs/heads/experiment/black-coop")
EXPECTED_ENV = {
    "GITHUB_ACTIONS": "true",
    "RUNNER_ENVIRONMENT": "github-hosted",
    "RUNNER_OS": "Linux",
    "GITHUB_REPOSITORY": "alwansan/BO",
    "GITHUB_REF": "refs/heads/experiment/black-coop",
    "GITHUB_WORKFLOW_REF": WORKFLOW_REF,
    "GITHUB_JOB": "integrated-pair",
}


class DependencyBlocked(RuntimeError):
    pass


def allowed_environment(environ, release):
    return (all(environ.get(k) == v for k, v in EXPECTED_ENV.items())
            and release.get("ID") == "ubuntu" and release.get("VERSION_ID") == "24.04")


def ensure_libpulse(sdk, report, *, probe, command, environ=None, release=None):
    """Report fixed categories and return only after an exact resolved ldd query.

    No second attempt, no fallback package manager, no escalation beyond the
    runner's normal noninteractive sudo policy. Caller invokes this once.
    """
    if environ is None:
        environ = os.environ
    if release is None:
        release = platform.freedesktop_os_release()
    report.update({"scope": "authorized_integrated_pair_hosted_ubuntu_24_04",
                   "attempted": False, "installAttempted": False, "verified": False})
    if not allowed_environment(environ, release):
        report["outcome"] = "environment_not_authorized"
        raise DependencyBlocked("fixture_dependency_environment_not_authorized")
    before = probe(sdk)
    report["before"] = before
    if before.get("lddExitCode") != 0:
        report["outcome"] = "dependency_query_not_confirmed"
        raise DependencyBlocked("fixture_dependency_query_not_confirmed")
    status = before.get("status")
    if status == "resolved":
        report.update(verified=True, outcome="already_resolved_no_install")
        return
    if status != "missing":
        report["outcome"] = "exact_missing_dependency_not_proven"
        raise DependencyBlocked("fixture_dependency_missing_not_proven")
    report["attempted"] = True
    report["outcome"] = "apt_update_started"
    try:
        result = command(["sudo", "-n", "apt-get", "update", "-qq"],
                         timeout=180, check=False)
        report["aptUpdateExitCode"] = result.returncode
        if result.returncode:
            report["outcome"] = "apt_update_denied_or_failed"
            raise DependencyBlocked("fixture_dependency_apt_update_failed")
        report["installAttempted"] = True
        report["outcome"] = "apt_install_started"
        result = command(["sudo", "-n", "apt-get", "install", "-y",
                          "--no-install-recommends", "libpulse0"],
                         timeout=180, check=False)
        report["aptInstallExitCode"] = result.returncode
        # Even on install failure, retain the exact postcondition when the
        # dependency probe is available; never proceed on nonzero apt status.
        after = probe(sdk)
        report["after"] = after
        if (result.returncode != 0 or after.get("lddExitCode") != 0
                or after.get("status") != "resolved"):
            report["outcome"] = "apt_install_or_resolution_failed"
            raise DependencyBlocked("fixture_dependency_install_or_resolution_failed")
        report.update(verified=True, outcome="libpulse0_repair_verified")
    except (OSError, subprocess.TimeoutExpired):
        report["outcome"] = "apt_command_unavailable_or_timed_out"
        raise DependencyBlocked("fixture_dependency_apt_command_failed") from None
