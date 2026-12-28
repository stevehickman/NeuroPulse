package life.neurone.core.testing

import kotlinx.coroutines.runBlocking
import org.junit.jupiter.api.Test
import org.junit.platform.engine.TestExecutionResult
import org.junit.platform.engine.discovery.DiscoverySelectors.selectClass
import org.junit.platform.launcher.TestExecutionListener
import org.junit.platform.launcher.TestIdentifier
import org.junit.platform.launcher.core.LauncherDiscoveryRequestBuilder
import org.junit.platform.launcher.core.LauncherFactory
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertTrue

/**
 * A test JUnit would not run fails the run. The JUnit version and the setting that do it are in app/android/build.gradle.kts, for
 * every module; this runs JUnit on [SkippedTestGuardFixture] with the settings this test run was given, so losing either fails here.
 */
class SkippedTestGuardTests {
    // @verifies-none harness self-check: the build's guard against a test JUnit skips, not a requirement of the product
    @Test fun a_test_junit_would_skip_fails_the_run() {
        val results = run(SkippedTestGuardFixture::class.java)
        val failure = assertNotNull(results.failures.singleOrNull(), "a test that JUnit skips did not fail the run").message.orEmpty()
        for (name in listOf("returnsAValue", "suspends", "isPrivate")) assertTrue("$name(" in failure, "$name is not named in: $failure")
        assertEquals(emptyList(), results.passed)
    }

    // @verifies-none harness self-check: the run above fails for the skipped tests and not for every class
    @Test fun a_class_whose_tests_all_run_passes() {
        val results = run(SkippedTestGuardGoodFixture::class.java)
        assertEquals(emptyList(), results.failures)
        assertEquals(listOf("runs()"), results.passed)
    }

    private class Results(val failures: List<Throwable>, val passed: List<String>)

    private fun run(fixture: Class<*>): Results {
        val failures = mutableListOf<Throwable>()
        val passed = mutableListOf<String>()
        val request = LauncherDiscoveryRequestBuilder.request().selectors(selectClass(fixture)).build()
        LauncherFactory.create().execute(request, object : TestExecutionListener {
            override fun executionFinished(id: TestIdentifier, result: TestExecutionResult) {
                result.throwable.ifPresent { failures += it }
                if (id.isTest && result.status == TestExecutionResult.Status.SUCCESSFUL) passed += id.displayName
            }
        })
        return Results(failures, passed)
    }
}

/** Tests JUnit skips. The build keeps this class out of the module's own run (common/core/build.gradle.kts). */
@Suppress("JUnitMalformedDeclaration", "unused")
internal class SkippedTestGuardFixture {
    // @verifies-none fixture of SkippedTestGuardTests
    @Test fun returnsAValue() = runBlocking { "a value" }

    // @verifies-none fixture of SkippedTestGuardTests
    @Test suspend fun suspends() {}

    // @verifies-none fixture of SkippedTestGuardTests
    @Test private fun isPrivate() {}
}

internal class SkippedTestGuardGoodFixture {
    // @verifies-none fixture of SkippedTestGuardTests
    @Test fun runs() = runBlocking {}
}
