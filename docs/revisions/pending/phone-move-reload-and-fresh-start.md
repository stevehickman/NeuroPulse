## DHF
author: NeurOne Software Engineering
text: **{NP-SW-001 from → to}: after a move the new phone's running app reads what it was sent, and the old phone starts afresh once it has been cleared (`SWR-MG-06`, `SWR-MG-10`, with `SWR-MG-03` and `SWR-MG-08`). {NP-SW-CLOUDSTORE-001 from → to}: a call that fails at the confirmation of a restore does not end it as failed.**
## NP-SW-001
author: NeurOne Software Engineering
text: **§6.3.7: `SWR-MG-06`: the run that clears a phone after a move ends with the clear, as after an erase: a phone starts afresh in place and says what is still to be done, a computer offers only to close the app. `SWR-MG-10`: whatever the route, the running app reads at once what a restore put under it, also when the restore was cut short. `SWR-MG-03`: the report of a restore that opened another person's profile stays until it is read. `SWR-MG-08`: a call that fails at the confirmation counts as a write that did not land, never as a failed restore; a clear whose storage throws has failed and can be tried again. `SWR-MG-11`, `SWR-MG-17`: what is built. Tested on the desktop target, not on a device.**
## NP-SW-CLOUDSTORE-001
author: NeurOne Software Engineering
text: **§2: a call that fails at the confirmation of a restore counts as a confirmation that did not land, and no longer ends the flow `route_unavailable` (`SWR-MG-08`).**
