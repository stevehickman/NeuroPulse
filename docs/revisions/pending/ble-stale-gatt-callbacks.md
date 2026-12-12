## DHF
author: NeurOne Software Engineering
text: **{NP-SW-001 from → to}: new `REQ-SW03-86`, the Android central acts only on GATT callbacks from the one connection handle it holds: it closes the previous handle before connecting again and closes a handle whose link went down, and a callback from any other handle changes nothing and is not passed on.**
## NP-SW-001
author: NeurOne Software Engineering
text: **§5.3.1: new `REQ-SW03-86`: the Android central acts on a GATT callback only from the one `BluetoothGatt` it holds; (a) connecting releases (disconnects, then closes) the handle held before the next is opened, (b) a callback from any other handle changes nothing the central holds, reaches nothing in the GATT manager and releases that handle, (c) the handle held is released once it reports its link down. Found in the cross-vendor review of `REQ-SW03-85`.**
