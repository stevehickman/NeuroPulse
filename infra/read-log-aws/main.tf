# NeurOne analytics read log — AWS side (NP-ANALYTICS-001 §7.7, §7.8; OI-PRIV-47; REQ-SW03-42 (g)).
#
# Apply this in an AWS account of its own, under an AWS Organization, separate from any account that runs the analytics host,
# with the Privacy Lead as its only administrator (§7.8). Nothing here is applied by CI or by the repository: see README.md.
#
#   the locked bucket   S3 Object Lock in COMPLIANCE mode, 12 months, then deleted by a lifecycle rule (§7.7; CNIL 2021-122)
#   A8                  a CloudWatch alarm when the bucket receives no object for HEARTBEAT_SECONDS x HEARTBEAT_MISSED
#   A9                  CloudTrail (management events and the bucket's object-level write events) -> EventBridge -> SNS
#   A5 (Cognito)        account and permission changes in the user pool -> EventBridge -> SNS, within the week
#   the alert channel   email to role addresses (decided 2026-11-29): three SNS topics, immediate, week and CEO
#   the identity provider  an Amazon Cognito user pool for oauth2-proxy: no self sign-up, multi-factor sign-in required
#   the forwarder       an IAM user that may only put objects in the bucket and publish to the three topics

terraform {
  required_version = ">= 1.5"
  required_providers {
    aws = {
      source  = "hashicorp/aws"
      version = "~> 5.0"
    }
  }
}

provider "aws" {
  region = var.region
}

locals {
  # §7.7: kept for 12 months, rolling, from each entry's creation, then deleted (CNIL recommendation 2021-122).
  retention_years = 1
  # Expire one day past the lock, so a leap year's 366th day is still inside it; S3 removes a version only once its lock ends.
  expire_after_days = 366
  # A8: the same figures as read_log.py HEARTBEAT_SECONDS and HEARTBEAT_MISSED (UC-221). ci/test_posthog_read_log_pipeline.py
  # checks that the two agree.
  heartbeat_seconds = 300
  heartbeat_missed  = 3
  log_bucket        = "${var.name_prefix}-analytics-read-log"
  trail_bucket      = "${var.name_prefix}-analytics-read-log-trail"
}

data "aws_caller_identity" "me" {}

# ── The locked bucket ─────────────────────────────────────────────────────────────────────────────────────────────────────────

resource "aws_s3_bucket" "log" {
  bucket              = local.log_bucket
  object_lock_enabled = true
  force_destroy       = false
  lifecycle {
    prevent_destroy = true
  }
}

resource "aws_s3_bucket_versioning" "log" {
  bucket = aws_s3_bucket.log.id
  versioning_configuration {
    status = "Enabled"
  }
}

resource "aws_s3_bucket_object_lock_configuration" "log" {
  bucket     = aws_s3_bucket.log.id
  depends_on = [aws_s3_bucket_versioning.log]
  rule {
    default_retention {
      mode  = "COMPLIANCE"
      years = local.retention_years
    }
  }
}

resource "aws_s3_bucket_lifecycle_configuration" "log" {
  bucket     = aws_s3_bucket.log.id
  depends_on = [aws_s3_bucket_versioning.log]
  rule {
    id     = "delete-after-12-months"
    status = "Enabled"
    filter {}
    expiration {
      days = local.expire_after_days
    }
    noncurrent_version_expiration {
      noncurrent_days = 1
    }
    abort_incomplete_multipart_upload {
      days_after_initiation = 1
    }
  }
}

resource "aws_s3_bucket_public_access_block" "log" {
  bucket                  = aws_s3_bucket.log.id
  block_public_acls       = true
  block_public_policy     = true
  ignore_public_acls      = true
  restrict_public_buckets = true
}

resource "aws_s3_bucket_ownership_controls" "log" {
  bucket = aws_s3_bucket.log.id
  rule {
    object_ownership = "BucketOwnerEnforced"
  }
}

resource "aws_s3_bucket_server_side_encryption_configuration" "log" {
  bucket = aws_s3_bucket.log.id
  rule {
    apply_server_side_encryption_by_default {
      sse_algorithm = "AES256"
    }
  }
}

resource "aws_s3_bucket_policy" "log" {
  bucket = aws_s3_bucket.log.id
  policy = jsonencode({
    Version = "2012-10-17"
    Statement = [{
      Sid       = "DenyInsecureTransport"
      Effect    = "Deny"
      Principal = "*"
      Action    = "s3:*"
      Resource  = [aws_s3_bucket.log.arn, "${aws_s3_bucket.log.arn}/*"]
      Condition = { Bool = { "aws:SecureTransport" = "false" } }
    }]
  })
}

# Request metrics, so CloudWatch counts the objects put into the bucket (A8).
resource "aws_s3_bucket_metric" "log" {
  bucket = aws_s3_bucket.log.id
  name   = "EntireBucket"
}

# ── The alert channel: email to role addresses (decided 2026-11-29) ──────────────────────────────────────────────────────────

resource "aws_sns_topic" "immediate" {
  name = "${var.name_prefix}-read-log-immediate"
}

resource "aws_sns_topic" "week" {
  name = "${var.name_prefix}-read-log-week"
}

resource "aws_sns_topic" "ceo" {
  name = "${var.name_prefix}-read-log-ceo"
}

resource "aws_sns_topic_subscription" "immediate" {
  topic_arn = aws_sns_topic.immediate.arn
  protocol  = "email"
  endpoint  = var.privacy_lead_email
}

resource "aws_sns_topic_subscription" "week" {
  topic_arn = aws_sns_topic.week.arn
  protocol  = "email"
  endpoint  = var.privacy_lead_email
}

resource "aws_sns_topic_subscription" "ceo" {
  topic_arn = aws_sns_topic.ceo.arn
  protocol  = "email"
  endpoint  = var.ceo_email
}

resource "aws_sns_topic_policy" "alerts" {
  for_each = {
    immediate = aws_sns_topic.immediate.arn
    week      = aws_sns_topic.week.arn
    ceo       = aws_sns_topic.ceo.arn
  }
  arn = each.value
  policy = jsonencode({
    Version = "2012-10-17"
    Statement = [{
      Sid       = "AwsAlertSources"
      Effect    = "Allow"
      Principal = { Service = ["events.amazonaws.com", "cloudwatch.amazonaws.com"] }
      Action    = "sns:Publish"
      Resource  = each.value
      Condition = { StringEquals = { "aws:SourceAccount" = data.aws_caller_identity.me.account_id } }
    }]
  })
}

# ── A8: the read log stops arriving ──────────────────────────────────────────────────────────────────────────────────────────

resource "aws_cloudwatch_metric_alarm" "a8" {
  alarm_name          = "${var.name_prefix}-read-log-A8-stopped"
  alarm_description   = "A8 (NP-ANALYTICS-001 §7.7): no read-log object for HEARTBEAT_SECONDS x HEARTBEAT_MISSED. The forwarder writes a heartbeat every HEARTBEAT_SECONDS, so this means it has stopped or cannot reach the bucket."
  namespace           = "AWS/S3"
  metric_name         = "PutRequests"
  dimensions          = { BucketName = aws_s3_bucket.log.id, FilterId = aws_s3_bucket_metric.log.name }
  statistic           = "Sum"
  period              = local.heartbeat_seconds
  evaluation_periods  = local.heartbeat_missed
  threshold           = 1
  comparison_operator = "LessThanThreshold"
  treat_missing_data  = "breaching"
  alarm_actions       = [aws_sns_topic.immediate.arn]
  ok_actions          = [aws_sns_topic.immediate.arn]
}

# ── A9: tampering with the audit trail ───────────────────────────────────────────────────────────────────────────────────────

resource "aws_s3_bucket" "trail" {
  bucket              = local.trail_bucket
  object_lock_enabled = true
  force_destroy       = false
  lifecycle {
    prevent_destroy = true
  }
}

resource "aws_s3_bucket_versioning" "trail" {
  bucket = aws_s3_bucket.trail.id
  versioning_configuration {
    status = "Enabled"
  }
}

resource "aws_s3_bucket_object_lock_configuration" "trail" {
  bucket     = aws_s3_bucket.trail.id
  depends_on = [aws_s3_bucket_versioning.trail]
  rule {
    default_retention {
      mode  = "COMPLIANCE"
      years = local.retention_years
    }
  }
}

resource "aws_s3_bucket_lifecycle_configuration" "trail" {
  bucket     = aws_s3_bucket.trail.id
  depends_on = [aws_s3_bucket_versioning.trail]
  rule {
    id     = "delete-after-12-months"
    status = "Enabled"
    filter {}
    expiration {
      days = local.expire_after_days
    }
    noncurrent_version_expiration {
      noncurrent_days = 1
    }
  }
}

resource "aws_s3_bucket_public_access_block" "trail" {
  bucket                  = aws_s3_bucket.trail.id
  block_public_acls       = true
  block_public_policy     = true
  ignore_public_acls      = true
  restrict_public_buckets = true
}

resource "aws_s3_bucket_policy" "trail" {
  bucket = aws_s3_bucket.trail.id
  policy = jsonencode({
    Version = "2012-10-17"
    Statement = [
      {
        Sid       = "CloudTrailAclCheck"
        Effect    = "Allow"
        Principal = { Service = "cloudtrail.amazonaws.com" }
        Action    = "s3:GetBucketAcl"
        Resource  = aws_s3_bucket.trail.arn
      },
      {
        Sid       = "CloudTrailWrite"
        Effect    = "Allow"
        Principal = { Service = "cloudtrail.amazonaws.com" }
        Action    = "s3:PutObject"
        Resource  = "${aws_s3_bucket.trail.arn}/AWSLogs/${data.aws_caller_identity.me.account_id}/*"
        Condition = { StringEquals = { "s3:x-amz-acl" = "bucket-owner-full-control" } }
      },
      {
        Sid       = "DenyInsecureTransport"
        Effect    = "Deny"
        Principal = "*"
        Action    = "s3:*"
        Resource  = [aws_s3_bucket.trail.arn, "${aws_s3_bucket.trail.arn}/*"]
        Condition = { Bool = { "aws:SecureTransport" = "false" } }
      },
    ]
  })
}

resource "aws_cloudtrail" "read_log" {
  name                          = "${var.name_prefix}-read-log"
  s3_bucket_name                = aws_s3_bucket.trail.id
  include_global_service_events = true
  is_multi_region_trail         = true
  enable_log_file_validation    = true
  depends_on                    = [aws_s3_bucket_policy.trail]
  event_selector {
    read_write_type           = "WriteOnly"
    include_management_events = true
    data_resource {
      type   = "AWS::S3::Object"
      values = ["${aws_s3_bucket.log.arn}/"]
    }
  }
}

resource "aws_cloudwatch_event_rule" "a9" {
  name        = "${var.name_prefix}-read-log-A9"
  description = "A9 (NP-ANALYTICS-001 §7.7): the locked bucket's lock, retention, lifecycle or policy changed, a deletion attempted, or the trail that watches it changed."
  event_pattern = jsonencode({
    "detail-type" = ["AWS API Call via CloudTrail"]
    detail = {
      "$or" = [
        {
          eventSource       = ["s3.amazonaws.com"]
          requestParameters = { bucketName = [aws_s3_bucket.log.id, aws_s3_bucket.trail.id] }
          eventName = [
            "PutObjectLockConfiguration", "PutBucketObjectLockConfiguration", "PutObjectRetention", "PutObjectLegalHold",
            "PutBucketLifecycle", "PutBucketLifecycleConfiguration", "DeleteBucketLifecycle", "PutBucketPolicy",
            "DeleteBucketPolicy", "PutBucketVersioning", "PutBucketAcl", "PutBucketOwnershipControls",
            "PutBucketPublicAccessBlock", "DeleteBucketPublicAccessBlock", "PutBucketEncryption", "DeleteBucketEncryption",
            "DeleteObject", "DeleteObjects", "DeleteBucket",
          ]
        },
        {
          eventSource = ["cloudtrail.amazonaws.com"]
          eventName   = ["StopLogging", "DeleteTrail", "UpdateTrail", "PutEventSelectors", "PutInsightSelectors"]
        },
      ]
    }
  })
}

resource "aws_cloudwatch_event_target" "a9_privacy_lead" {
  rule = aws_cloudwatch_event_rule.a9.name
  arn  = aws_sns_topic.immediate.arn
}

resource "aws_cloudwatch_event_target" "a9_ceo" {
  rule = aws_cloudwatch_event_rule.a9.name
  arn  = aws_sns_topic.ceo.arn
}

# ── The identity provider: Amazon Cognito (decided 2026-11-27) ───────────────────────────────────────────────────────────────

resource "aws_cognito_user_pool" "analytics" {
  name                = "${var.name_prefix}-analytics"
  deletion_protection = "ACTIVE"
  # Only CEO-approved accounts exist (§7.7): nobody can sign themselves up.
  admin_create_user_config {
    allow_admin_create_user_only = true
  }
  # The account reads every installation's timeline: two distinct factors (NIST SP 800-63B-4, AAL2; checked 2026-12-10, OI-PRIV-47).
  mfa_configuration = "ON"
  software_token_mfa_configuration {
    enabled = true
  }
  # NIST SP 800-63B-4, Password Verifiers: at least 8 characters for a password used only with a second factor, and no composition rules.
  password_policy {
    minimum_length                   = 8
    require_lowercase                = false
    require_uppercase                = false
    require_numbers                  = false
    require_symbols                  = false
    temporary_password_validity_days = 7
  }
  # No self-service reset by email: a lost factor goes back to an administrator, so a reset cannot step around the approval.
  account_recovery_setting {
    recovery_mechanism {
      name     = "admin_only"
      priority = 1
    }
  }
  lifecycle {
    prevent_destroy = true
  }
}

resource "aws_cognito_user_pool_domain" "analytics" {
  domain       = var.cognito_domain_prefix
  user_pool_id = aws_cognito_user_pool.analytics.id
}

resource "aws_cognito_user_pool_client" "oauth2_proxy" {
  name                                 = "oauth2-proxy"
  user_pool_id                         = aws_cognito_user_pool.analytics.id
  generate_secret                      = true
  allowed_oauth_flows_user_pool_client = true
  allowed_oauth_flows                  = ["code"]
  allowed_oauth_scopes                 = ["openid", "email"]
  callback_urls                        = ["https://${var.posthog_host}/oauth2/callback"]
  logout_urls                          = ["https://${var.posthog_host}/"]
  supported_identity_providers         = ["COGNITO"]
  prevent_user_existence_errors        = "ENABLED"
  explicit_auth_flows                  = ["ALLOW_USER_SRP_AUTH", "ALLOW_REFRESH_TOKEN_AUTH"]
}

# A5 for the identity provider: an account or permission created, changed or removed, within the week (§7.7). The forwarder
# raises A5 for ClickHouse users and grants; PostHog's own account changes are A5 too, once the proxy sees them (OI-PRIV-47).
resource "aws_cloudwatch_event_rule" "a5_cognito" {
  name        = "${var.name_prefix}-read-log-A5-cognito"
  description = "A5 (NP-ANALYTICS-001 §7.7): an account, factor or client of the analytics user pool created, changed or removed."
  event_pattern = jsonencode({
    "detail-type" = ["AWS API Call via CloudTrail"]
    detail = {
      eventSource       = ["cognito-idp.amazonaws.com"]
      requestParameters = { userPoolId = [aws_cognito_user_pool.analytics.id] }
      eventName = [
        "AdminCreateUser", "AdminDeleteUser", "AdminEnableUser", "AdminDisableUser", "AdminAddUserToGroup",
        "AdminRemoveUserFromGroup", "AdminSetUserPassword", "AdminResetUserPassword", "AdminSetUserMFAPreference",
        "AdminUpdateUserAttributes", "CreateUserPoolClient", "UpdateUserPoolClient", "DeleteUserPoolClient", "UpdateUserPool",
        "SetUserPoolMfaConfig", "CreateIdentityProvider", "UpdateIdentityProvider", "DeleteIdentityProvider", "CreateGroup",
        "DeleteGroup", "UpdateGroup",
      ]
    }
  })
}

resource "aws_cloudwatch_event_target" "a5_cognito" {
  rule = aws_cloudwatch_event_rule.a5_cognito.name
  arn  = aws_sns_topic.week.arn
}

# ── The forwarder's own credentials ──────────────────────────────────────────────────────────────────────────────────────────
# It may put objects under read-log/ and publish to the three topics, and nothing else: it cannot read, list or delete the log.
# Its access key is created by hand and kept on the analytics host only; it is not created here, so it never enters the state.

resource "aws_iam_user" "forwarder" {
  name = "${var.name_prefix}-read-log-forwarder"
}

resource "aws_iam_user_policy" "forwarder" {
  name = "put-entries-and-publish-alerts"
  user = aws_iam_user.forwarder.name
  policy = jsonencode({
    Version = "2012-10-17"
    Statement = [
      {
        Sid      = "PutEntries"
        Effect   = "Allow"
        Action   = "s3:PutObject"
        Resource = "${aws_s3_bucket.log.arn}/read-log/*"
      },
      {
        Sid      = "PublishAlerts"
        Effect   = "Allow"
        Action   = "sns:Publish"
        Resource = [aws_sns_topic.immediate.arn, aws_sns_topic.week.arn, aws_sns_topic.ceo.arn]
      },
    ]
  })
}
