## DHF
author: NeurOne Software Engineering
text: **{NP-SW-001 from → to}: new `REQ-SW03-85`, every BLE central calls the GATT manager on the app's main thread, in order (the Android GATT callbacks on the main looper, the desktop event thread posting to the main thread).**
## NP-SW-001
author: NeurOne Software Engineering
text: **§5.3.1: new `REQ-SW03-85`: every call a BLE central makes to the GATT manager comes on the app's main thread, one at a time and in the order the platform reported it; (a) the desktop event thread only posts, (b) Android asks for its GATT callbacks on the main looper. The manager and the stores it writes hold no lock, so a callback run elsewhere could lose a profile edit or the tag-migration record of `REQ-FAULTMSG-01` (c).**
