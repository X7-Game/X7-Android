import javax.inject.Inject
import org.gradle.process.ExecOperations

plugins {
    id("com.android.application")
}

// The version is the number of commits: a build made here and one made by
// GitHub Actions from the same commit get the same number (CI checks out
// the whole history for it).
val commitCount: Int = runCatching {
    val p = ProcessBuilder("git", "rev-list", "--count", "HEAD")
        .directory(rootDir).redirectErrorStream(true).start()
    val out = p.inputStream.bufferedReader().readText().trim()
    if (p.waitFor() == 0) out.toInt() else null
}.getOrNull() ?: 1

// Release signing: CI writes the X7_KEYSTORE secret to a file and passes
// its path. Without it the build uses this machine's debug key.
val releaseKeystore: String? = System.getenv("X7_KEYSTORE")?.takeIf { File(it).isFile }

// Optional ScreenScraper developer id/password, from the build environment
// (CI: secrets SS_DEV_ID / SS_DEV_PASSWORD). Passed to CMake into a
// generated header in the build dir; never committed or printed. Without
// them the ScreenScraper source is disabled and the free sources still run.
val ssDevId: String = System.getenv("SS_DEV_ID")?.trim() ?: ""
val ssDevPassword: String = System.getenv("SS_DEV_PASSWORD")?.trim() ?: ""

// Only the asan test build is asked for (assembleAsan, installAsan ...):
// arm64-v8a alone, as AddressSanitizer's wrap.sh and runtime are packaged
// for it only.
val asanOnly: Boolean = gradle.startParameter.taskNames.any {
    it.substringAfterLast(':').contains("Asan", ignoreCase = false)
}

// python3 on Linux and macOS, python on Windows
val pythonExe: String = System.getenv("PYTHON")
    ?: if (System.getProperty("os.name").lowercase().contains("windows")) "python" else "python3"

/** The APK's assets: the packed models, the sounds, the licences, the
 * glyph tables (tools/android/mkassets.py). */
abstract class MkAssets @Inject constructor(private val execOps: ExecOperations) : DefaultTask() {
    @get:InputFiles
    @get:PathSensitive(PathSensitivity.RELATIVE)
    abstract val sources: ConfigurableFileCollection

    @get:Input
    abstract val python: Property<String>

    @get:InputFile
    @get:PathSensitive(PathSensitivity.RELATIVE)
    abstract val script: RegularFileProperty

    @get:OutputDirectory
    abstract val outputDir: DirectoryProperty

    @TaskAction
    fun run() {
        execOps.exec {
            commandLine(python.get(), "-B", script.get().asFile.absolutePath,
                outputDir.get().asFile.absolutePath)
        }
    }
}

/** The "asan" build type's AddressSanitizer runtime (the NDK's
 * libclang_rt.asan-aarch64-android.so), packaged next to the app's library
 * so wrap.sh can preload it. */
abstract class CopyAsanRuntime @Inject constructor(private val fs: FileSystemOperations) : DefaultTask() {
    @get:Internal
    abstract val ndkDir: DirectoryProperty

    @get:OutputDirectory
    abstract val outputDir: DirectoryProperty

    @TaskAction
    fun run() {
        val rt = project.fileTree(ndkDir.dir("toolchains/llvm/prebuilt")) {
            include("**/lib/clang/*/lib/linux/libclang_rt.asan-aarch64-android.so")
        }.files.firstOrNull() ?: throw GradleException("NDK ASan runtime not found in ${ndkDir.get()}")
        fs.copy {
            from(rt)
            into(outputDir.dir("arm64-v8a"))
        }
    }
}

val mkAssets = tasks.register<MkAssets>("mkAssets") {
    python.set(pythonExe)
    script.set(rootProject.file("tools/android/mkassets.py"))
    sources.from(
        rootProject.fileTree("assets/models"),
        rootProject.fileTree("assets/sfx"),
        rootProject.fileTree("assets/i18n/fonts"),
        rootProject.fileTree("tools/frontend"),
        rootProject.fileTree("tools/models"),
        rootProject.fileTree("tools/android"),
    )
}

android {
    namespace = "io.github.x7game"
    compileSdk = 35
    ndkVersion = "27.2.12479018"

    defaultConfig {
        applicationId = "io.github.x7game"
        minSdk = 28
        targetSdk = 35
        versionCode = commitCount
        versionName = "0.1.$commitCount"
        ndk {
            // the asan test build is arm64-v8a only (a build type's own
            // abiFilters are added to these, not replacing them)
            abiFilters += if (asanOnly) listOf("arm64-v8a")
                else listOf("arm64-v8a", "armeabi-v7a")
        }
        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DSS_DEV_ID=$ssDevId",
                    "-DSS_DEV_PASSWORD=$ssDevPassword",
                )
            }
        }
    }

    signingConfigs {
        if (releaseKeystore != null) create("x7") {
            storeFile = file(releaseKeystore)
            storePassword = System.getenv("X7_KEYSTORE_PASSWORD")?.takeIf { it.isNotEmpty() } ?: "android"
            keyAlias = System.getenv("X7_KEY_ALIAS")?.takeIf { it.isNotEmpty() } ?: "androiddebugkey"
            keyPassword = System.getenv("X7_KEY_PASSWORD")?.takeIf { it.isNotEmpty() } ?: "android"
        }
    }

    buildTypes {
        val signing = signingConfigs.findByName("x7") ?: signingConfigs.getByName("debug")
        release {
            isMinifyEnabled = false
            signingConfig = signing
        }
        debug {
            // the frontend's own code is C: the debug build is the
            // release build with debug symbols, not a slower one
            isJniDebuggable = true
        }
        // A test build for stress-testing the UI (adb shell monkey):
        // AddressSanitizer on the native library (arm64 only) and
        // X7_TEST_SAFE, which turns every destructive or outward action into
        // a logged no-op. Its own package (installs beside the real app) and
        // no HOME category (src/asan/AndroidManifest.xml).
        // Build: .\gradlew.bat assembleAsan
        create("asan") {
            initWith(getByName("debug"))
            applicationIdSuffix = ".asan"
            versionNameSuffix = "-asan"
            isDebuggable = true
            isJniDebuggable = true
            externalNativeBuild {
                cmake {
                    arguments += listOf("-DX7_ASAN=ON", "-DX7_TEST_SAFE=ON")
                }
            }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    // the glyph tables are mapped from the APK where they lie
    androidResources {
        noCompress += listOf("x7f")
    }

    // the library stays uncompressed and page-aligned in the APK: it is
    // mapped from there, never extracted onto the storage
    packaging {
        jniLibs {
            useLegacyPackaging = false
        }
    }
}

androidComponents {
    // asan: the runtime is packaged, and the libraries are extracted onto
    // the device (wrap.sh runs from there and preloads the runtime)
    onVariants(selector().withBuildType("asan")) { variant ->
        variant.packaging.jniLibs.useLegacyPackaging.set(true)
        variant.packaging.jniLibs.excludes.add("**/armeabi-v7a/**")
        val copyRt = tasks.register<CopyAsanRuntime>("copyAsanRuntime") {
            ndkDir.set(androidComponents.sdkComponents.ndkDirectory)
        }
        variant.sources.jniLibs?.addGeneratedSourceDirectory(copyRt, CopyAsanRuntime::outputDir)
    }
    onVariants { variant ->
        variant.sources.assets?.addGeneratedSourceDirectory(mkAssets, MkAssets::outputDir)
    }
}
