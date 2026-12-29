"""Select trusted PR and main artifacts without mixing files across workflow runs."""

import json
import os
import subprocess
import sys
import time
from pathlib import Path

from release import validate_version


def api(endpoint):
    return json.loads(subprocess.check_output(["gh", "api", endpoint], text=True, timeout=60))


def available(base, run_id, name, get):
    artifacts = get(f"{base}/runs/{run_id}/artifacts?name={name}")["artifacts"]
    return any(a["name"] == name and not a["expired"] for a in artifacts)


def pr_bundle(number, tree):
    return f"pr-{int(number)}-{tree}"


def select_pr(repo, sha, tree, get=api):
    """Reuse only an owner-built, same-repository PR merged into this exact commit."""
    owner = repo.split("/")[0]
    root = f"repos/{repo}"
    for pr in get(f"{root}/commits/{sha}/pulls"):
        head = pr["head"]
        if not (
            pr["merged_at"]
            and pr["merge_commit_sha"] == sha
            and pr["base"]["ref"] == "main"
            and pr["user"]["login"] == owner
            and head["repo"]
            and head["repo"]["full_name"] == repo
        ):
            continue
        name = pr_bundle(pr["number"], tree)
        base = f"{root}/actions"
        query = f"{base}/workflows/desktop.yml/runs?event=pull_request&head_sha={head['sha']}&per_page=100"
        for run in get(query)["workflow_runs"]:
            if (
                run["status"] == "completed"
                and run["conclusion"] == "success"
                and run["event"] == "pull_request"
                and run["head_sha"] == head["sha"]
                and run["head_repository"]
                and run["head_repository"]["full_name"] == repo
                and run["actor"]["login"] == owner
                and run["triggering_actor"]["login"] == owner
                and available(base, run["id"], name, get)
            ):
                return int(run["id"]), name
    return None


def select(repo, sha, get=api, sleep=time.sleep, attempts=90):
    """Return a trusted run ID, or None when a fresh build is needed."""
    base = f"repos/{repo}/actions"
    query = f"{base}/workflows/desktop.yml/runs?branch=main&event=push&head_sha={sha}&per_page=100"
    for attempt in range(attempts):
        runs = [
            r
            for r in get(query)["workflow_runs"]
            if r["head_sha"] == sha
            and r["head_branch"] == "main"
            and r["event"] == "push"
            and r["head_repository"]["full_name"] == repo
        ]
        # Repeated pushes of one commit can have different outcomes. Never fall
        # back to an older success while the latest push is running or failed.
        latest = max(runs, key=lambda run: run["run_number"], default=None)
        if latest is None:
            # Give a concurrent main push time to appear in the API.
            if attempt > 0:
                return None
        elif latest["status"] == "completed":
            if latest["conclusion"] != "success":
                raise RuntimeError("The main build failed or was cancelled. Retry it before releasing.")
            run_id = int(latest["id"])
            return run_id if available(base, run_id, "release-bundle", get) else None
        if attempt + 1 < attempts:
            print(f"Waiting for desktop.yml on main at {sha}", flush=True)
            sleep(20)
    raise TimeoutError("The main build is still running. Retry after it completes.")


def plan():
    tree = subprocess.check_output(["git", "rev-parse", "HEAD^{tree}"], text=True).strip()
    event = os.environ["GITHUB_EVENT_NAME"]
    name = "release-bundle"
    source = None
    if event == "pull_request":
        name = pr_bundle(os.environ["PR_NUMBER"], tree)
    elif event == "push" and os.environ["GITHUB_REF"] == "refs/heads/main":
        source = select_pr(os.environ["GITHUB_REPOSITORY"], os.environ["GITHUB_SHA"], tree)
    with open(os.environ["GITHUB_OUTPUT"], "a") as output:
        print(f"bundle={name}", file=output)
        if source:
            print(f"run_id={source[0]}", file=output)
            print(f"artifact={source[1]}", file=output)
    print(f"Tree {tree}: " + (f"reusing PR run {source[0]}" if source else "build all platforms"))


def select_release():
    validate_version(Path("CMakeLists.txt").read_text(), os.environ["GITHUB_REF_NAME"])
    commit = subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    if commit != os.environ["GITHUB_SHA"]:
        raise RuntimeError("Checked out a different commit")
    subprocess.run(["git", "merge-base", "--is-ancestor", commit, "origin/main"], check=True)
    source = select(os.environ["GITHUB_REPOSITORY"], commit)
    print(f"Using main run {source}" if source else "No retained bundle. Rebuilding the tagged commit.")
    with open(os.environ["GITHUB_OUTPUT"], "a") as output:
        print(f"run_id={source or ''}", file=output)


if __name__ == "__main__":
    if sys.argv[1:] == ["--plan"]:
        plan()
    else:
        select_release()
