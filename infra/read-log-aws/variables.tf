# NeurOne analytics read log — AWS side (NP-ANALYTICS-001 §7.7, §7.8; OI-PRIV-47). Inputs.

variable "region" {
  description = "An EU region wherever EU users are in scope (NP-ANALYTICS-001 §6.3, §7.7): Frankfurt or Ireland."
  type        = string
  default     = "eu-central-1"
  validation {
    condition     = contains(["eu-central-1", "eu-west-1", "eu-west-3", "eu-north-1", "eu-south-1", "eu-south-2", "eu-central-2"], var.region)
    error_message = "The read log is kept in an EU region (NP-ANALYTICS-001 §7.7). Change this list only with that section."
  }
}

variable "name_prefix" {
  description = "Prefix for every resource name. Bucket names are global, so it should be unique to the company."
  type        = string
}

variable "privacy_lead_email" {
  description = "The Privacy Lead's ROLE address (for example privacy-lead@...), not a person's own: it survives a change of person (decided 2026-11-29)."
  type        = string
}

variable "ceo_email" {
  description = "The CEO's role address. Copied on A9 and on alerts caused by the Privacy Lead's own account (§7.7)."
  type        = string
}

variable "posthog_host" {
  description = "The analytics host name the sign-in proxy serves, for the Cognito callback (https://<host>/oauth2/callback)."
  type        = string
}

variable "cognito_domain_prefix" {
  description = "The prefix of the Cognito hosted sign-in domain (<prefix>.auth.<region>.amazoncognito.com)."
  type        = string
}
