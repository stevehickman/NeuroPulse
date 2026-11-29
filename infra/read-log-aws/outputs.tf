# NeurOne analytics read log — AWS side. What the analytics host's forwarder and oauth2-proxy need.

output "read_log_bucket" {
  description = "READLOG_BUCKET for read_log_forwarder.py."
  value       = aws_s3_bucket.log.id
}

output "sns_topic_immediate" {
  description = "SNS_TOPIC_IMMEDIATE."
  value       = aws_sns_topic.immediate.arn
}

output "sns_topic_week" {
  description = "SNS_TOPIC_WEEK."
  value       = aws_sns_topic.week.arn
}

output "sns_topic_ceo" {
  description = "SNS_TOPIC_CEO."
  value       = aws_sns_topic.ceo.arn
}

output "forwarder_iam_user" {
  description = "Create this user's access key by hand and put it on the analytics host only."
  value       = aws_iam_user.forwarder.name
}

output "oidc_issuer_url" {
  description = "oauth2-proxy --oidc-issuer-url."
  value       = "https://cognito-idp.${var.region}.amazonaws.com/${aws_cognito_user_pool.analytics.id}"
}

output "oauth2_proxy_client_id" {
  description = "oauth2-proxy --client-id. The client secret is read from the console or the state, never committed."
  value       = aws_cognito_user_pool_client.oauth2_proxy.id
}
