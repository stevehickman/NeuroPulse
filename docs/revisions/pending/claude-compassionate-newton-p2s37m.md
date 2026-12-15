## DHF
author: NeurOne Software Engineering
text: **{NP-INFRA-001 from → to}, {NP-MAN-OPS-001 from → to}: the SHDR fleet database's deployment rules that the ingest cannot check are recorded and checked (`OI-PRIV-76` (b), `REQ-SHDR-23`): pgaudit object auditing of every person's read and write and never of an arriving upload, the audit log kept and reviewed under `NP-ANALYTICS-001` §7.7's policy, the month keys owned by the ingest's own account, encrypted and out of every backup, and root held by at most two people; a resent upload writes nothing (`OI-PRIV-76` (d)); a month's batch is measured, and does not fit the service at fleet size (`OI-FLEET-03`).**
## NP-INFRA-001
author: NeurOne Software Engineering
text: **§3.4 item 5: a resent upload writes nothing, and what is left (`OI-PRIV-76` (d)); how long a month's batch takes, measured, and why the service must stream it (`OI-PRIV-76` (c), `OI-FLEET-03`). Item 6 (new): the deployment rules the ingest cannot check (`REQ-SHDR-23`): pgaudit object auditing through `np_auditor`, never of an upload's staging; the audit log's store, retention and review; the month-key directory; no superuser login and root held by at most two; what remains.**
## NP-MAN-OPS-001
author: NeurOne Software Engineering
text: **§1: a second chapter. §9 (new): the SHDR fleet database: what a deployment needs, the eight set-up steps, eleven checks, what they cannot show, the record and the maintenance (`REQ-SHDR-23`, `OI-PRIV-76` (b)). §8: two rows. Not yet exercised.**
