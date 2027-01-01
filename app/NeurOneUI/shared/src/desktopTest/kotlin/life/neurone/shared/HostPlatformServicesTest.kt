package life.neurone.shared

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertTrue

/** [HostPlatformServices] has every member of the seam and a default for none, so the compiler holds each host to all of them. */
class HostPlatformServicesTest {

    // @verifies REQ-SW03-88#a
    @Test
    fun a_host_has_no_default_to_fall_back_on() {
        val seam = PlatformServices::class.java
        val host = HostPlatformServices::class.java
        val withDefault = defaultsOf(seam)
        assertTrue("getQrScanner" in withDefault && "fleetTransport" in withDefault, "the defaults are found: $withDefault")

        val stated = host.declaredMethods.map { it.name }.toSet()
        assertEquals(emptySet(), withDefault - stated, "add these to HostPlatformServices with no default, and then to every host")
        assertEquals(emptySet(), defaultsOf(host), "HostPlatformServices gives a default, so a host can say nothing about it")
    }

    /** The members of [type] with a body: Kotlin compiles each into the interface's `DefaultImpls`, or into the interface itself. */
    private fun defaultsOf(type: Class<*>): Set<String> {
        val nested = type.declaredClasses.firstOrNull { it.simpleName == "DefaultImpls" }?.declaredMethods.orEmpty()
        return (nested.toList() + type.declaredMethods.filter { it.isDefault }).filterNot { it.isSynthetic }.map { it.name }.toSet()
    }
}
