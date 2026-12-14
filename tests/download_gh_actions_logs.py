#!/usr/bin/env python3
"""Download GitHub Actions workflow-run logs as ZIP archives.

Examples:
  python3 download_gh_actions_logs.py https://github.com/llnl/Silo/actions/runs/44009493004
  python3 download_gh_actions_logs.py 44009493004 --repo llnl/Silo --extract
  python3 download_gh_actions_logs.py https://github.com/llnl/Silo/actions/runs/44009493004 --all-attempts

Optional authentication: set GH_TOKEN or GITHUB_TOKEN. Public repositories
may be accessed anonymously, subject to GitHub's rate limits.
"""

import argparse
import os
from pathlib import Path
import re
import sys
import time
from urllib.error import HTTPError, URLError
from urllib.parse import urlsplit
from urllib.request import Request, build_opener, HTTPRedirectHandler
import zipfile

API = "https://api.github.com"
UA = "github-actions-log-downloader/1.0"
RUN_URL = re.compile(r"^https://github\.com/([^/]+)/([^/]+)/actions/runs/(\d+)(?:/.*)?$")
REPO = re.compile(r"^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$")


def parse_run(value, repo):
    match = RUN_URL.match(value.rstrip("/"))
    if match:
        owner, name, run = match.groups()
        return f"{owner}/{name}", int(run)
    if not value.isdecimal() or not repo or not REPO.fullmatch(repo):
        raise ValueError("Supply a GitHub Actions run URL, or numeric run ID with --repo OWNER/REPO")
    return repo, int(value)


def headers(token):
    h = {"Accept": "application/vnd.github+json", "User-Agent": UA,
         "X-GitHub-Api-Version": "2022-11-28"}
    if token:
        h["Authorization"] = f"Bearer {token}"
    return h


def request_url(url, token):
    return Request(url, headers=headers(token))


def api_get_json(url, token):
    import json
    with build_opener().open(request_url(url, token), timeout=40) as response:
        return json.load(response)


def download_zip(url, token, destination):
    # GitHub responds with a short-lived redirect to a ZIP hosted elsewhere.
    # urllib follows this redirect automatically. For security, auth credentials
    # should not be forwarded to arbitrary redirect destinations.
    class StripAuthOnRedirect(HTTPRedirectHandler):
        def redirect_request(self, req, fp, code, msg, hdrs, newurl):
            result = super().redirect_request(req, fp, code, msg, hdrs, newurl)
            if result is not None:
                old = urlsplit(req.full_url)
                new = urlsplit(newurl)
                if (old.scheme, old.netloc) != (new.scheme, new.netloc):
                    result.remove_header("Authorization")
            return result

    opener = build_opener(StripAuthOnRedirect())
    temporary = destination.with_name(destination.name + ".part")
    try:
        with opener.open(request_url(url, token), timeout=90) as response, temporary.open("wb") as out:
            while True:
                chunk = response.read(1024 * 1024)
                if not chunk:
                    break
                out.write(chunk)
        if not zipfile.is_zipfile(temporary):
            raise ValueError("Downloaded response is not a valid ZIP archive")
        temporary.replace(destination)
    finally:
        temporary.unlink(missing_ok=True)


def safe_extract(archive, destination):
    destination.mkdir(parents=True, exist_ok=True)
    root = destination.resolve()
    with zipfile.ZipFile(archive) as zf:
        for item in zf.infolist():
            resolved = (root / item.filename).resolve()
            if not resolved.is_relative_to(root):
                raise ValueError(f"Unsafe ZIP member path: {item.filename}")
            # Avoid following symlinks encoded in ZIP attributes.
            if ((item.external_attr >> 16) & 0o170000) == 0o120000:
                raise ValueError(f"ZIP contains symlink: {item.filename}")
        zf.extractall(root)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("run", help="Actions run URL or numeric run ID")
    parser.add_argument("--repo", help="OWNER/REPO, needed when passing a numeric run ID")
    parser.add_argument("--output", "-o", type=Path, default=Path("."), help="Output directory (default: current directory)")
    parser.add_argument("--extract", action="store_true", help="Extract ZIP files into subdirectories, retaining original ZIPs")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--attempt", type=int, metavar="N", help="Download only attempt N")
    group.add_argument("--all-attempts", action="store_true", help="Download each attempt, including reruns")
    args = parser.parse_args()
    try:
        repo, run_id = parse_run(args.run, args.repo)
        if args.attempt is not None and args.attempt < 1:
            parser.error("--attempt must be positive")
        token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
        run = api_get_json(f"{API}/repos/{repo}/actions/runs/{run_id}", token)
        total = int(run.get("run_attempt", 1))
        if args.attempt and args.attempt > total:
            parser.error(f"run has only {total} attempt(s)")
        attempts = (range(1, total + 1) if args.all_attempts else
                    [args.attempt] if args.attempt else [None])
        args.output.mkdir(parents=True, exist_ok=True)
        for attempt in attempts:
            suffix = f"_attempt{attempt}" if attempt is not None else ""
            name = f"{repo.replace('/', '_')}_run{run_id}{suffix}"
            endpoint = (f"{API}/repos/{repo}/actions/runs/{run_id}/attempts/{attempt}/logs"
                        if attempt is not None else f"{API}/repos/{repo}/actions/runs/{run_id}/logs")
            archive = args.output / f"{name}.zip"
            print(f"Downloading {endpoint}", flush=True)
            download_zip(endpoint, token, archive)
            print(f"Saved {archive} ({archive.stat().st_size:,} bytes)")
            if args.extract:
                target = args.output / name
                safe_extract(archive, target)
                print(f"Extracted into {target}")
        return 0
    except HTTPError as exc:
        messages = {401: "Authentication failed; verify GH_TOKEN/GITHUB_TOKEN.",
                    403: "Access denied or API rate limit reached; check token permissions.",
                    404: "Run/logs unavailable, inaccessible, or expired.",
                    410: "Logs have expired or were deleted."}
        print(f"GitHub HTTP {exc.code}: {messages.get(exc.code, exc.reason)}", file=sys.stderr)
        return 1
    except (URLError, OSError, ValueError, zipfile.BadZipFile) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
