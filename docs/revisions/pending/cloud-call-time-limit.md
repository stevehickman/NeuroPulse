## DHF
author: NeurOne Software Engineering
text: **{NP-SW-001 from → to}, {NP-SW-CLOUDSTORE-001 from → to}: a cloud service that goes silent, or a connection that is lost, part way through an answer no longer keeps the app waiting without end on Android and on a computer (`SWR-MG-21` (f), new).**
## NP-SW-001
author: NeurOne Software Engineering
text: **§6.3.7: `SWR-MG-21` (f), new: a call to a cloud service that is not answered, or whose answer stops part way, ends by the time its limit has passed and counts as no answer. Android's and the computer's transport did this only up to the answer's headers; both now do it for the whole call, and one set of checks runs against both. iOS's limit is its system's and has no test.**
## NP-SW-CLOUDSTORE-001
author: NeurOne Software Engineering
text: **§4c.9: what the app does with a cloud service that goes silent (`SWR-MG-21` (f)): what was wrong in Android's and the computer's transport and how it was measured, how each platform keeps the limit, and what the limit costs: on Android and on a computer a bundle that takes longer than 120 s to download is not restored.**
