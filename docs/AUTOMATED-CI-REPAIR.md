# Automated develop CI repair

The ChatGPT monitoring task checks develop hourly. The Native host tests workflow can also invoke Codex immediately after a failed develop push, once per original run. It uses a read-only AI job, source-only patch validation in a separate job, then an isolated repair branch and PR. No AI job has repository write access. Main, stable releases, test scripts and CI settings are not repair targets.

## Enable immediate repair

1. Add an OpenAI API project key as the repository Actions secret OPENAI_API_KEY. Set project usage alerts and appropriate limits. API usage is separately billed.
2. In repository Actions general settings, allow GitHub Actions to create pull requests if desired. The job uses the ephemeral GitHub token and does not need a personal access token.
3. On the next failed develop push, check the repair jobs in the original workflow. If a proposal passes host tests, the workflow publishes a branch and explicitly dispatches full native CI. Review the PR and verify Windows CI before merging. If PR creation is blocked, the branch and dispatched run may still exist.
4. Remove the API secret to disable immediate Codex repair; the hourly ChatGPT monitor is separate.

The immediate path is intentionally limited to one attempt per original failed run. Repair-branch and manual runs never trigger another AI repair. The hourly monitor may handle further narrowly scoped attempts within its separate three-attempt policy. No automatic merge is enabled in this GitHub workflow. Unknown failures and non-source fixes require review.

This workflow is deliberately attached to the existing host-tests workflow on develop, not a workflow_run listener that would need a default-branch definition. It uses the repository's SHA-256-compatible checkout. The API secret cannot be created by the repository connector. The failure path requires end-to-end verification after configuration.
