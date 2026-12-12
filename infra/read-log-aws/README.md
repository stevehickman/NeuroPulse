# Analytics read log: AWS side

`NP-ANALYTICS-001` §7.7 and §7.8 · `OI-PRIV-47` · `REQ-SW03-42` (g). AWS and Amazon Cognito are working assumptions (the user,
2026-11-27), and email to role addresses is the alert channel (2026-11-29).

**Nothing here has been applied.** CI checks it on every change: the `read-log-terraform` job of `posthog-infra-ci.yml` runs
`terraform fmt -check`, `terraform init -backend=false` and `terraform validate`, with no backend and no AWS credentials, at the
version in `.github/toolchain.json` (`OI-PRIV-47`). `ci/test_posthog_read_log_pipeline.py` checks the settings the policy depends
on, by reading the text. Run `terraform init && terraform plan` in the account before the first apply.

## What it creates

| Part | What | Why |
|---|---|---|
| Locked bucket | S3, Object Lock in **compliance** mode for 1 year, a lifecycle rule that deletes each object after 366 days, versioning, no public access, TLS only | §7.7: write-once, kept 12 months, then deleted. Compliance mode means not even the account's root user can delete an object early |
| A8 | A CloudWatch alarm on the bucket's `PutRequests`: fewer than 1 in each of 3 periods of 300 s → the immediate topic | The forwarder writes a heartbeat every 300 s (`read_log.py`, `UC-221`) |
| A9 | CloudTrail (management events, plus the bucket's object-level write events) into a second locked bucket. An EventBridge rule for lock, retention, lifecycle, policy, encryption and deletion events on either bucket, and for changes to the trail itself → the immediate topic and the CEO's topic | §7.7: A9 goes to the Privacy Lead at once, with the CEO copied |
| A5 (Cognito) | An EventBridge rule for account, factor, client and group changes in the user pool → the week topic | §7.7: A5 goes within the week |
| Alert channel | Three SNS topics (immediate, week, CEO) with email subscriptions to the role addresses | Decided 2026-11-29 |
| Identity provider | A Cognito user pool: administrators create accounts (no self sign-up), multi-factor sign-in (TOTP) is required, and recovery is by an administrator only. An app client for `oauth2-proxy` | §7.7 and §7.8 |
| Forwarder credentials | An IAM user that may `s3:PutObject` under `read-log/` and `sns:Publish` to the three topics, and nothing else | It cannot read, list or delete the log |

## Before applying

1. **Create an AWS account for this alone**, under an AWS Organization, separate from any account that runs the analytics host.
   Make the Privacy Lead its only administrator. Whoever administers that account can stop the trail, and A9 is what would notice.
2. **Keep the Terraform state in that account** (an S3 backend in it, for example). The state holds the Cognito client secret.
3. Fill in `terraform.tfvars`: `name_prefix`, `privacy_lead_email` and `ceo_email` (role addresses, not personal ones),
   `posthog_host`, `cognito_domain_prefix`, and `region` (Frankfurt or Ireland where EU users are in scope).

## After applying

1. Each role address receives an SNS confirmation email. **No alert is delivered until it is confirmed.**
2. Create the forwarder's access key in the console (IAM → the forwarder user → Security credentials). Put it on the analytics
   host only, as the forwarder's `AWS_ACCESS_KEY_ID` and `AWS_SECRET_ACCESS_KEY`.
3. Create the Analytics Lead's Cognito account only after the CEO's approval (§7.7). The creation raises A5, and the approval goes
   into the Privacy Lead's review records.
4. Configure `oauth2-proxy` from the outputs. Two of these settings carry the policy:

   ```
   --provider=oidc  --oidc-issuer-url=<oidc_issuer_url>  --client-id=<oauth2_proxy_client_id>  --client-secret=<from the console>
   --user-id-claim=cognito:username   # the read log's `who` is the account name, not an email address
   --request-logging=false            # oauth2-proxy's request log writes the raw path, analytics IDs included (§7.8)
   --set-xauthrequest=true            # so /oauth2/auth returns X-Auth-Request-User to page_recorder.py
   --email-domain=*  --reverse-proxy=true
   ```

5. Put the outputs and the forwarder's key in the analytics host's `.env` (its read-log section names each one), and create
   `read-log-approved.json` from the example beside it. `docker-compose.neurone.yml` already runs the page recorder, the
   forwarder, `oauth2-proxy` with the settings above, and the daily `drift_check.py`, and the Caddyfile sends every PostHog page
   through the recorder. On the running stack, confirm that a signed-out browser is sent to the sign-in, that a page read
   arrives in the bucket, and which value `X-Auth-Request-User` carries (the approved list must name exactly that).

## What this does not do

- **A4** (a PostHog page reached without passing the proxy) has no detector. The stack prevents it instead: PostHog is reachable
  only through Caddy, which sends every page through the recorder (`ci/test_posthog_infra.py` P4 for the published ports).
- **B1 to B3** wait for a baseline (§7.7).
- **Confirming an alert email arrives** is a manual step after the first apply. Send a test publish to each topic.
