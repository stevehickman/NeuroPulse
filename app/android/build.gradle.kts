// Plugin versions, once. Every module applies these by id with no version of its own, so Kotlin, Compose
// and AGP are the same version in :core, :shared (Compose Multiplatform), :app (Android), :desktop and
// :web — a module that named its own version would load a second copy of the plugin.
plugins {
    kotlin("multiplatform") version "2.0.21" apply false
    kotlin("android") version "2.0.21" apply false
    kotlin("plugin.serialization") version "2.0.21" apply false
    kotlin("plugin.compose") version "2.0.21" apply false
    id("org.jetbrains.compose") version "1.7.3" apply false
    id("com.android.application") version "8.9.3" apply false
    id("com.android.library") version "8.9.3" apply false
}

// Dependency locking (OI-SOUPKT-01 item 3). Only the classpaths that ship are locked: the runtime classpaths of the
// production targets and the native targets' compile klibs. Test classpaths, the Kotlin and Android build tooling
// (compiler, AGP's unified test platform, lint) never reach a user's device, and locking them put their advisories
// (netty, protobuf, an old guava) into the scan as if they were product SOUP. Every version in this build is fixed, so
// locking pins little; the lock files are the record of what resolved, the input of the vulnerability scan
// (.github/workflows/dependency-scan.yml) and the thing a changed transitive version shows up in review against.
// LENIENT: a library missing from a lock file does not fail a build, so a new dependency is never blocked by a stale
// lock; the scan job fails on drift instead. Regenerate (delete the old files first):
//   gradle :core:resolveAndLockAll :cloudstore:resolveAndLockAll :cloudauth:resolveAndLockAll :shared:resolveAndLockAll :desktop:resolveAndLockAll :web:resolveAndLockAll --write-locks
allprojects {
    dependencyLocking {
        lockAllConfigurations()
        lockMode.set(LockMode.LENIENT)
    }
    tasks.register("resolveAndLockAll") {
        notCompatibleWithConfigurationCache("resolves configurations at execution time")
        doLast {
            configurations
                .filter { it.isCanBeResolved }
                .filter { c ->
                    val shipped = c.name.endsWith("RuntimeClasspath", ignoreCase = true) || c.name.endsWith("CompileKlibraries")
                    shipped && !c.name.contains("test", ignoreCase = true)
                }
                .forEach { runCatching { it.resolve() } }
        }
    }
}

// JUnit 5, once, for every module that runs its tests on it. JUnit ignores a `@Test` function that returns a value (in Kotlin,
// `fun x() = runBlocking { … }` returns what its last line returns), is private, or is a `suspend` function. Up to 5.12 it said
// nothing, so two tests never ran while the build was green and scripts/req-trace.ts counted them. Since 5.13 it reports each as a
// warning when it looks for tests, and the property below makes a warning fail the run. Both halves are here and not in the modules,
// so a module added later has them, whatever version it or kotlin-test names. SkippedTestGuardTests (:core) fails if either is lost.
// JUnit 4 (:app) refuses such a class itself. Not JUnit 6: it needs Kotlin 2.2.
val junitJupiterVersion = "5.14.5"
val junitPlatformVersion = "1.14.5"
allprojects {
    configurations.configureEach {
        resolutionStrategy.eachDependency {
            when (requested.group) {
                "org.junit", "org.junit.jupiter" -> useVersion(junitJupiterVersion)
                "org.junit.platform" -> useVersion(junitPlatformVersion)
            }
        }
    }
    tasks.withType<Test>().configureEach {
        systemProperty("junit.platform.discovery.issue.severity.critical", "warning")
        // The report names the test only in its message, which the console leaves out by default.
        testLogging.exceptionFormat = org.gradle.api.tasks.testing.logging.TestExceptionFormat.FULL
    }
}

// The user documents (docs/external-facing and the controlled documents it lists), staged once for every package that ships them:
// the APK's assets, the desktop installers' resources, the browser bundle and (by its own script phase) the iOS app.
// scripts/stage-user-docs.ts decides what is included: every document the README lists ships, a draft included.
val userDocsRepoRoot: java.io.File = rootProject.projectDir.parentFile.parentFile
// The controlled documents the README links as `../np_<name>.md`, read as scripts/stage-user-docs.ts reads them. Only these are
// inputs: another controlled document is not packaged, so a change to it must not re-stage (NP-SW-CI-001 §6.22.10).
val userDocsLinked: List<java.io.File> = Regex("""\]\(\.\./(np_[a-z0-9_]+\.md)\)""")
    .findAll(java.io.File(userDocsRepoRoot, "docs/external-facing/README.md").readText())
    .map { java.io.File(userDocsRepoRoot, "docs/${it.groupValues[1]}") }
    .distinct()
    .toList()
val userDocsStageDir: Provider<Directory> = layout.buildDirectory.dir("generated/user-docs")
val stageUserDocs by tasks.registering(Exec::class) {
    group = "build"
    description = "Stages the user documents (docs/external-facing and the controlled user documents) into build/generated/user-docs/user-docs."
    inputs.dir(java.io.File(userDocsRepoRoot, "docs/external-facing")).withPathSensitivity(PathSensitivity.RELATIVE)
    inputs.files(userDocsLinked).withPathSensitivity(PathSensitivity.RELATIVE)
    inputs.file(java.io.File(userDocsRepoRoot, "scripts/stage-user-docs.ts")).withPathSensitivity(PathSensitivity.RELATIVE)
    outputs.dir(userDocsStageDir)
    workingDir = userDocsRepoRoot
    commandLine("bun", "scripts/stage-user-docs.ts", "--out", userDocsStageDir.get().asFile.absolutePath)
}
