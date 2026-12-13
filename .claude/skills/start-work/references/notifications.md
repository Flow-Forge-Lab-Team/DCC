# Stuck and manual-PC alerts

Use the bundled sender beside SKILL.md; it needs Python 3, no repository
`scripts/` directory. The configured Mac sends Discord alerts. Other hosts
retain the event and hand it to the coordinator on that Mac when local delivery
is unavailable. Notification delivery never clears needs-greg or needs-pc.

## Configure the sending Mac

Create `~/.config/agent-work/notifications.json` with mode 0600:

```json
{"enabled": true, "keychain_service": "captain-hook-discord-webhook"}
```

Store the webhook only in macOS Keychain under that service and the current
login account; `keychain_account` may select another account in the config.
Never put the webhook in event files, arguments or logs. The sender is opt-in;
a missing config disables delivery. It reports unsupported-platform on hosts
without its Unix locking/deadline APIs, and credential-unavailable without the
Mac Keychain command or configured credential.

## Record and send

Resolve `<skill-dir>` to the directory containing this SKILL.md installation.
Use the verified origin owner/repo, PR number, full current head SHA, issue key
and reason (`needs-greg` or `manual-PC`). Build the JSON with a serializer,
using exactly these seven fields:

```json
{
  "event_id": "start-work:<owner/repo>:<PR-number>:<full-head-SHA>:<reason>",
  "workflow": "start-work",
  "repo": "<owner/repo>",
  "issue_ids": ["<issue-key>"],
  "status": "needs-input",
  "pr_url": "https://github.com/<owner/repo>/pull/<PR-number>",
  "next_action": "<short blocker/remedy or exact manual check and pass condition>"
}
```

Keep only role labels and counts in next_action. Store the event as
`<git-common-dir>/workflow-notify/<PR-number>/<full-head-SHA>/<reason>.json` (resolve the
common directory with `git rev-parse --path-format=absolute --git-common-dir`).
Create its directories with mode 0700 and the file with mode 0600. This retains
the handoff outside the issue worktree. Reuse the same event_id on retries;
a changed head or reason has a distinct ID. Never add transcripts or secrets.

Validate once, then send once using the same retained event:

```text
python3 <skill-dir>/workflow-notify --event <event.json> --dry-run
python3 <skill-dir>/workflow-notify --event <event.json>
```

Only `notification delivered` or `notification skipped: already sent` confirms
this host delivered the event. Dry-run is validation, not delivery. Any other
result, including disabled, unsupported-platform, credential-unavailable,
timeout or delivery-failed, must be reported in the PR handoff and to the
coordinator with the retained event path and safe event JSON so a remote Mac
can recreate the file. Ask the configured Mac coordinator to send that event; do not silently claim an alert or blindly retry. Keep the
original label/check hold and stop for the required decision or manual pass.

Delivery has a 10 second whole-invocation deadline and host-local deduplication;
it suppresses mentions and redacts diagnostics. Failed delivery does not mark
an event sent. A crash after remote acceptance can leave delivery ambiguous;
there is no cross-host deduplication.
