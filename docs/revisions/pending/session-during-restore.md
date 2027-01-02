## DHF
author: NeurOne Software Engineering
text: **{NP-SW-001 from → to}: a helmet's session that ends while a restore is still finishing no longer overwrites the history that was restored, and is no longer lost (`SWR-MG-10`).**
## NP-SW-001
author: NeurOne Software Engineering
text: **§6.3.7: `SWR-MG-10`: the running app reads what a restore wrote once it is all written and read back, before the old phone is told and before a backup's recordings are copied, instead of when the restore ends. A session that ended in between was saved with the old history over the restored one, or was lost.** `MigrationFlow.run` tells the app once for a restore, also for one that stops part way, and not for one that wrote no item. The shared core names the item in each write that restores one. Tests in `MigrationFlowTests`, `DirectMoveReceiveTest` and `MigrationRestoreClearTest`.
