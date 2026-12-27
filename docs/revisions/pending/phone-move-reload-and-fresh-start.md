## DHF
author: NeurOne Software Engineering
text: **{NP-SW-001 from → to}: after a move the new phone's running app reads what it was sent, and the old phone starts afresh once it has been cleared (`SWR-MG-06`, `SWR-MG-10`, with `SWR-MG-03` and `SWR-MG-08`); the panic control is over the pages before the app too (`SWR-SS-09`). {NP-SW-CLOUDSTORE-001 from → to}: a call that fails at the confirmation of a restore does not end it as failed.**
## NP-SW-001
author: NeurOne Software Engineering
text: **§6.3.7: `SWR-MG-06`: the run that clears a phone after a move ends with the clear, as after an erase: a phone starts afresh in place and says what is still to be done, a computer offers only to close the app; a clear that stopped part way leaves no way back to the app. `SWR-MG-10`: whatever the route, the running app reads what a restore put under it as soon as the restore ends, also when it was cut short. `SWR-MG-03`: the report of a restore that opened another person's profile stays until it is read. `SWR-MG-08`: a call that fails at the confirmation counts as a write that did not land, never as a failed restore; a clear whose storage throws has failed and can be tried again. What a clear that stopped part way leaves for a later clear or erase is recorded as not covered (`SWR-MG-08`, `SWR-MG-17`). `SWR-MG-11`, `SWR-MG-17`: what is built. §6.3.6: `SWR-SS-09`: the panic control is over the choice of a profile and each person's first pages too, in the same place. Tested on the desktop target, not on a device.**
## NP-SW-CLOUDSTORE-001
author: NeurOne Software Engineering
text: **§2: a call that fails at the confirmation of a restore counts as a confirmation that did not land, and no longer ends the flow `route_unavailable` (`SWR-MG-08`).**
