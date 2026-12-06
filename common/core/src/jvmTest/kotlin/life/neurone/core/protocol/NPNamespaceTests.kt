package life.neurone.core.protocol

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * `zone` and `condition` top-level blocks, and the single namespace they
 * populate (NP-NPPS-REF-001 §1.6, §8, §9). Closes OI-NPPS-MOBILE-01: this
 * parser raised "Unexpected keyword" on both blocks until Rev 10, so the
 * shipped definition files could not be loaded at all.
 */
class NPNamespaceTests {

    private fun parse(text: String) = NPPSParser.parse(text)

    // MARK: the shipped library

    // @verifies REQ-NPPS-18
    @Test
    fun shippedDefinitionFilesLoadIntoOneNamespace() {
        val ns = NPBundledProtocols.namespace
        assertTrue(ns.zones.isNotEmpty(), "00-zones.npps contributed no zones")
        assertTrue(ns.conditions.isNotEmpty(), "00-conditions.npps contributed no conditions")
        assertNotNull(ns.zones["Frontal Left"], "the predefined lobe zones must be present")
    }

    // @verifies REQ-NPPS-08#c
    @Test
    fun everyShippedReferenceResolves() {
        // The point of the namespace: a protocol naming a zone or condition must
        // find it, whichever file defined it and in whatever order they loaded.
        assertEquals(
            emptyList(),
            validateNamespaceReferences(NPBundledProtocols.namespace),
            "every shipped protocol's zone and condition references must resolve",
        )
    }

    // @verifies REQ-NPPS-16
    @Test
    fun definitionsAreNotLibraryItems() {
        val ns = NPBundledProtocols.namespace
        assertEquals(NPBundledProtocols.protocolFiles.size, ns.runnableEntries.size)
        assertTrue(ns.runnableEntries.none { it is NPProtocolEntry.Zone })
        assertTrue(ns.runnableEntries.none { it is NPProtocolEntry.Condition })
    }

    // MARK: zone blocks

    // @verifies REQ-NPPS-08
    @Test
    fun zoneParsesSocketsAsASet() {
        val z = (parse("""zone "Z" { sockets: [5, 1, 5, 3] }""").single() as NPProtocolEntry.Zone).zone
        // Deduplicated and sorted, so two zones sharing a midline socket dose it once.
        assertEquals(listOf(1, 3, 5), z.sockets)
        assertTrue(!z.isPredefined, "a zone without an id is user-authored")
    }

    // @verifies REQ-NPPS-08
    @Test
    fun zoneWithIdIsPredefined() {
        val z = (parse("""zone "Z" { id: "40000001-0000-0000-0000-000000000000" sockets: [1] }""")
            .single() as NPProtocolEntry.Zone).zone
        assertTrue(z.isPredefined)
    }

    // @verifies REQ-NPPS-08
    @Test
    fun zoneRejectsIdsThatNameNoSocket() {
        for (bad in listOf("[0]", "[${SocketLattice.NP_SOCKET_ID_MAX + 1}]", "[1.5]", "[true]", "[\"x\"]")) {
            val e = assertFailsWith<NPPSError>("sockets: $bad must not parse") {
                parse("""zone "Z" { sockets: $bad }""")
            }
            assertTrue(
                e.message.orEmpty().contains("not a socket"),
                "error should name the problem, got: ${e.message}",
            )
        }
    }

    // @verifies REQ-NPPS-08
    @Test
    fun zoneTypeFilterParses() {
        val z = (parse("""zone "Z" { sockets: [1] types: [led_660, led_808] exclude_types: true }""")
            .single() as NPProtocolEntry.Zone).zone
        assertEquals(listOf("led_660", "led_808"), z.types)
        assertTrue(z.excludeTypes)
    }

    // MARK: condition blocks

    // @verifies REQ-NPPS-08
    @Test
    fun conditionParses() {
        val c = (parse(
            """condition "MDD" { id: "41000004-0000-0000-0000-000000000000" """ +
                """link: "https://example.org/mdd" code: "6A70" }"""
        ).single() as NPProtocolEntry.Condition).condition
        assertEquals("MDD", c.name)
        assertEquals("https://example.org/mdd", c.link)
        assertEquals("6A70", c.code)
    }

    // @verifies REQ-NPPS-08
    @Test
    fun aConditionWithoutALinkParsesWithAnEmptyLink() {
        // The shared parser (the core, as the web parser before it) accepts a condition with no `link`, and the
        // link is empty. An entry with no link cannot do the one job it exists for, and the link policy
        // refuses to open anything that is not an allowed https URL, so an empty link opens nothing.
        val c = (parse("""condition "No Link" { code: "6A70" }""").single() as NPProtocolEntry.Condition).condition
        assertEquals("", c.link)
        assertEquals("6A70", c.code)
    }

    // @verifies REQ-NPPS-36#a
    @Test
    fun aPulseShapeParsesAndRoundTrips() {
        val text = """pulse_shape "Slow swell" { duty: 80% ramp: 40% curve: linear }"""
        val shape = (parse(text).single() as NPProtocolEntry.PulseShape).shape
        assertEquals("Slow swell", shape.name)
        assertEquals(80.0, shape.dutyPercent)
        assertEquals(40.0, shape.rampPercent)
        assertEquals("linear", shape.curve)
        val again = (parse(NPPSSerializer().serialize(NPProtocolEntry.PulseShape(shape))).single() as NPProtocolEntry.PulseShape).shape
        assertEquals(shape.copy(id = null), again.copy(id = null))
    }

    // MARK: cross-file resolution

    // @verifies REQ-NPPS-08
    @Test
    fun referencesResolveAcrossFilesInEitherOrder() {
        val protocolFirst = parse(
            """
            protocol "P" {
                conditions: ["C"]
                pbm_transcranial { zones: ["Z"] irradiance: 300mW_cm2 wavelength: "808nm" }
            }
            """.trimIndent()
        )
        val definitionsSecond = parse(
            """
            zone "Z" { sockets: [1, 2] }
            condition "C" { link: "https://example.org/c" }
            """.trimIndent()
        )
        // Definition order and file boundaries must not matter: the whole tree
        // loads before anything is resolved.
        val ns = buildNamespace(protocolFirst + definitionsSecond).namespace
        assertEquals(emptyList(), validateNamespaceReferences(ns))
    }

    // @verifies REQ-NPPS-08#c
    @Test
    fun unresolvedReferencesAreReportedNotThrown() {
        val ns = buildNamespace(
            parse(
                """
                protocol "P" {
                    conditions: ["Missing Condition"]
                    pbm_transcranial { zones: ["Missing Zone"] irradiance: 300mW_cm2 wavelength: "808nm" }
                }
                """.trimIndent()
            )
        ).namespace
        val errors = validateNamespaceReferences(ns)
        assertEquals(2, errors.size, "both references are unresolved: $errors")
        assertTrue(errors.any { it.contains("Missing Condition") })
        assertTrue(errors.any { it.contains("Missing Zone") })
    }

    /**
     * A duplicate name is an ERROR and binds to NEITHER definition. Directory
     * traversal order is not guaranteed, so last-write-wins made the winning
     * definition a property of the file system — for a zone, a silent change of
     * which sockets get dosed. Leaving the name unbound is the only outcome
     * that is the same whatever the read order.
     */
    // @verifies REQ-NPPS-08#b
    @Test
    fun duplicateZoneNameIsAnErrorAndLeavesTheNameUndefined() {
        val build = buildNamespace(
            parse(
                """
                zone "Z" { sockets: [1] }
                zone "Z" { sockets: [2] }
                """.trimIndent()
            )
        )
        assertNull(build.namespace.zones["Z"], "a collided name must bind to neither definition")
        assertTrue(build.errors.any { it.contains("Duplicate zone name 'Z'") })
    }

    // @verifies REQ-NPPS-08#b
    @Test
    fun duplicateNameGivesTheSameAnswerInEitherReadOrder() {
        val first = parse("zone \"Z\" { sockets: [1] }")
        val second = parse("zone \"Z\" { sockets: [2] }")
        val forward = buildNamespace(first + second)
        val reverse = buildNamespace(second + first)
        assertNull(forward.namespace.zones["Z"])
        assertNull(reverse.namespace.zones["Z"])
        assertEquals(forward.errors, reverse.errors)
    }

    // @verifies REQ-NPPS-08#b
    @Test
    fun duplicateConditionNameIsAnErrorAndLeavesTheNameUndefined() {
        val build = buildNamespace(
            parse(
                """
                condition "C" { link: "https://x/1" }
                condition "C" { link: "https://x/2" }
                """.trimIndent()
            )
        )
        assertNull(build.namespace.conditions["C"])
        assertTrue(build.errors.any { it.contains("Duplicate condition name 'C'") })
    }

    // @verifies REQ-NPPS-08#b
    @Test
    fun aThirdDefinitionCannotReBindACollidedName() {
        val build = buildNamespace(
            parse(
                """
                zone "Z" { sockets: [1] }
                zone "Z" { sockets: [2] }
                zone "Z" { sockets: [3] }
                """.trimIndent()
            )
        )
        assertNull(build.namespace.zones["Z"])
        assertEquals(1, build.errors.size)
    }

    // MARK: protocol conditions / references

    // @verifies REQ-NPPS-11
    @Test
    fun protocolConditionsAndReferencesParseAndRoundTrip() {
        val script = """
            protocol "P" {
                version: "1.0"
                conditions: ["Major Depressive Disorder"]
                references: ["https://doi.org/10.1000/x", ["Cassano 2018", "https://doi.org/10.1089/y"]]
            }
        """.trimIndent()
        val p = (parse(script).single() as NPProtocolEntry.Single).protocol
        assertEquals(listOf("Major Depressive Disorder"), p.conditions)
        assertEquals(2, p.references.size)
        assertEquals("Cassano 2018", p.references[1].label)
        assertEquals("https://doi.org/10.1089/y", p.references[1].url)

        val out = NPPSSerializer().serialize(NPProtocolEntry.Single(p))
        val reparsed = (parse(out).single() as NPProtocolEntry.Single).protocol
        assertEquals(p.conditions, reparsed.conditions)
        assertEquals(p.references, reparsed.references)
    }

    // MARK: serialization

    // @verifies REQ-NPPS-11
    @Test
    fun zoneAndConditionRoundTrip() {
        val text = """
            zone "Crown" { sockets: [11, 16, 21] types: [led_660] }
            condition "C" { link: "https://example.org/c" code: "6A70" }
        """.trimIndent()
        val entries = parse(text)
        val s = NPPSSerializer()
        val out = entries.joinToString("\n\n") { s.serialize(it) }
        val again = parse(out)
        assertEquals(entries, again, "zone/condition blocks must survive serialize -> parse")
    }
}

/**
 * Visual delivery modes. `retinal_pbm` is implemented by every runtime and the
 * firmware (mode 2), but NP-NPPS-REF-001 §4.8 omitted it until Rev 11, and both
 * mobile enums carried a camelCase rawValue the parser could not read back.
 */
class NPVisualModeTests {

    private fun parse(text: String) = NPPSParser.parse(text)

    private fun modeOf(token: String): NPVisualStimParams.VisualMode {
        val e = parse("""protocol "P" { visual_stimulation { mode: $token } }""")
            .single() as NPProtocolEntry.Single
        return ((e.protocol.modalities.single().params) as NPModalityParams.VisualStimulation).params.mode
    }

    // @verifies REQ-NPPS-16
    @Test
    fun everyDocumentedModeParses() {
        assertEquals(NPVisualStimParams.VisualMode.BINOCULAR, modeOf("binocular"))
        assertEquals(NPVisualStimParams.VisualMode.EMDR, modeOf("emdr"))
        assertEquals(NPVisualStimParams.VisualMode.RETINAL_PBM, modeOf("retinal_pbm"))
        assertEquals(NPVisualStimParams.VisualMode.IRLT, modeOf("irlt"))
    }

    // @verifies REQ-NPPS-11
    @Test
    fun everyModeSurvivesSerializeThenParse() {
        // The bug: RETINAL_PBM and IRLT serialized as `retinalPBM` / `modeF`,
        // which the parser does not accept, so a round-trip silently reset them
        // to the default mode.
        for (mode in NPVisualStimParams.VisualMode.entries) {
            val proto = NPProtocolDefinition(
                name = "P",
                modalities = listOf(
                    NPProtocolModality(
                        params = NPModalityParams.VisualStimulation(NPVisualStimParams(mode = mode)),
                    ),
                ),
            )
            val text = NPPSSerializer().serialize(NPProtocolEntry.Single(proto))
            assertTrue(
                text.contains("mode: ${mode.rawValue}"),
                "serialized mode should be the NPPS token:\n$text",
            )
            val back = (parse(text).single() as NPProtocolEntry.Single)
                .protocol.modalities.single().params as NPModalityParams.VisualStimulation
            assertEquals(mode, back.params.mode, "mode must survive a round-trip")
        }
    }

    // @verifies REQ-NPPS-16
    @Test
    fun sessionWireNameIsSeparateFromTheNppsToken() {
        // The session descriptor's vocabulary is binocular / emdr / retinalPBM.
        // IRLT rides the retinalPBM path with the NIR flag, as the Windows
        // compiler already mapped it; "modeF" was never legal in that field.
        assertEquals("binocular", NPVisualStimParams.VisualMode.BINOCULAR.sessionWireName)
        assertEquals("emdr", NPVisualStimParams.VisualMode.EMDR.sessionWireName)
        assertEquals("retinalPBM", NPVisualStimParams.VisualMode.RETINAL_PBM.sessionWireName)
        assertEquals("retinalPBM", NPVisualStimParams.VisualMode.IRLT.sessionWireName)
    }
}

/**
 * A list element must be a bare identifier or a quoted string. Skipping anything
 * else silently split `[sleep, wind-down, recovery]` into four tags; the web
 * parser and the PEG grammar both reject the bare hyphenated form, so this one
 * corrupted data where the others refused it.
 */
class NPPSListElementTests {

    private fun parse(text: String) = NPPSParser.parse(text)

    // @verifies REQ-NPPS-16
    @Test
    fun quotedHyphenatedTagsSurviveIntact() {
        val e = parse("""protocol "P" { tags: [sleep, "wind-down", recovery] }""").single()
            as NPProtocolEntry.Single
        assertEquals(listOf("sleep", "wind-down", "recovery"), e.protocol.tags)
    }

    // @verifies REQ-NPPS-10#a
    @Test
    fun unquotedHyphenatedTagIsRejectedNotSplit() {
        assertFailsWith<NPPSError> { parse("""protocol "P" { tags: [sleep, wind-down, recovery] }""") }
    }

    // @verifies REQ-NPPS-18
    @Test
    fun theWholeShippedLibraryStillParses() {
        // The stricter rule must not reject anything actually shipped.
        assertEquals(
            NPBundledProtocols.protocolFiles.size,
            NPBundledProtocols.namespace.runnableEntries.size,
        )
    }
}

/**
 * A limits block must survive serialize -> parse. The serializer wrote the
 * retired iOS-era field names (`max_volume`, `max_binaural_hz`,
 * `max_isochronic_hz`, `max_intensity_mt`, `max_intensity_g`) that Rev 8
 * removed from this parser, so every one of those values was silently lost on
 * reload while the surrounding block still parsed.
 */
class NPLimitsRoundTripTests {

    // @verifies REQ-NPPS-11
    @Test
    fun everyLimitsFieldSurvivesSerializeThenParse() {
        val original = NPLimitsSet(
            name = "T1",
            level = NPLimitsSet.LimitLevel.GLOBAL,
            audioEntrainment = NPAudioEntrainmentLimits(
                maxVolumeDb = 85.0,
                maxBinauralBeatsHz = 100.0,
                maxIsochronicTonesHz = 90.0,
            ),
            tms = NPTMSLimits(maxIntensityPercentMT = 120),
            vibrotactile40hz = NPVibrotactileLimits(maxIntensityG = 1.2),
        )
        val text = NPPSSerializer().serialize(NPProtocolEntry.Limits(original))
        val back = (NPPSParser.parse(text).single()
            as NPProtocolEntry.Limits).limits

        assertEquals(85.0, back.audioEntrainment?.maxVolumeDb, "audio max_intensity:\n$text")
        assertEquals(100.0, back.audioEntrainment?.maxBinauralBeatsHz, "max_binaural_beats:\n$text")
        assertEquals(90.0, back.audioEntrainment?.maxIsochronicTonesHz, "max_isochronic_tones:\n$text")
        assertEquals(120, back.tms?.maxIntensityPercentMT, "max_intensity_pct_mt:\n$text")
        assertEquals(1.2, back.vibrotactile40hz?.maxIntensityG, "vibrotactile max_intensity:\n$text")
    }
}
