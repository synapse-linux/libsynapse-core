// SPDX-License-Identifier: MIT
workspace "libsynapse-core" "C4 architecture model for libsynapse-core (bounded C11 support library for Synapse first-party applications)." {

    model {
        developer = person "Synapse Application Developer" "Integrates libsynapse-core into first-party C11/C17 applications via include/synapse/core.h and pkg-config."

        consumers = softwareSystem "First-Party Synapse Applications" "Synapse CLIs, services, and backends linking dynamically against libsynapse-core.so.0." "External"
        toolchain = softwareSystem "Build & Packaging Toolchain" "C11 compiler (cc), ar, pkg-config, and separate synapse-pkgbuilds/libsynapse-core packaging pipeline." "External"
        kernelFs = softwareSystem "Linux Kernel & POSIX Filesystem" "POSIX.1-2008 VFS, regular files, procfs/sysfs virtual files, mkdir, mkstemp, fsync, and atomic rename." "External"
        processEnv = softwareSystem "Process Environment & stdio" "XDG_CONFIG_HOME, XDG_STATE_HOME, HOME environment variables and caller-owned FILE* output streams." "External"

        core = softwareSystem "libsynapse-core" "Small libc-only C11 support library exporting 10 bounded synapse_* helpers under SONAME libsynapse-core.so.0." {
            publicHeader = container "Public ABI Header" "Declares SYNAPSE_CORE_VERSION, SYNAPSE_PATH_MAX, and 10 synapse_* entry points." "C11 Header (include/synapse/core.h)"
            coreLib = container "Core Library Implementation" "Compiles src/core.c into libsynapse-core.so.0.1.0 and libsynapse-core.a with libc.so.6 as sole runtime dependency." "C11 / POSIX.1-2008 (src/core.c)" {
                fileIo = component "File I/O & Durability" "synapse_read_file, synapse_mkdir_p, and synapse_atomic_write." "C11 / POSIX"
                jsonOut = component "JSON String Serializer" "synapse_json_string streaming RFC control/quote escaping to FILE*." "C11 stdio"
                xdgPaths = component "XDG Path Resolver" "synapse_xdg_config_home and synapse_xdg_state_home with absolute-path checks." "C11 / POSIX getenv"
                textHelpers = component "Text & Value Helpers" "synapse_ascii_casecmp, synapse_fuzzy_score, synapse_trim, and synapse_parse_bool." "C11 string/ctype"
            }
            buildMeta = container "Build & pkg-config Metadata" "Compiles hardened PIC objects, creates SONAME symlinks, renders synapse-core.pc, and installs with DESTDIR." "GNU Make + pkg-config (Makefile, pkgconfig/synapse-core.pc.in)"
            testHarness = container "Unit Test Harness" "Dynamically links against build/libsynapse-core.so.0 via $ORIGIN rpath and verifies all helper families." "C11 Binary (tests/test_core.c -> build/test-core)"
        }

        developer -> core "Includes <synapse/core.h>, queries pkg-config synapse-core, runs make test"
        consumers -> core "Links dynamically to libsynapse-core.so.0" "C11 ABI"
        toolchain -> core "Builds, verifies ELF properties, stages DESTDIR, and packages release tags" "Make / pkg-config"
        core -> kernelFs "Performs capped reads, recursive mkdir, mkstemp, fchmod, fsync, rename" "POSIX.1-2008 syscalls"
        core -> processEnv "Reads XDG/HOME variables and writes escaped JSON strings to FILE*" "getenv / stdio"

        consumers -> publicHeader "Compiles against" "C11 #include <synapse/core.h>"
        consumers -> coreLib "Calls exported synapse_* symbols at runtime" "ELF dynamic linker (SONAME libsynapse-core.so.0)"
        testHarness -> publicHeader "Includes" "C11"
        testHarness -> coreLib "Exercises all helper paths" "Dynamic link (-Wl,-rpath,$ORIGIN)"
        buildMeta -> coreLib "Compiles and archives" "cc / ar"
        coreLib -> kernelFs "Calls fopen/fread, mkdir, mkstemp, fchmod, write, fsync, rename" "libc.so.6"
        coreLib -> processEnv "Reads environment variables and writes to FILE*" "libc.so.6"

        fileIo -> kernelFs "Bounded file reads, directory creation, atomic writes" "POSIX / stdio"
        jsonOut -> processEnv "Escapes strings to caller FILE*" "stdio fputc/fputs/fprintf"
        xdgPaths -> processEnv "Resolves XDG_* and HOME" "stdlib getenv"
        testHarness -> fileIo "Tests mkdir_p, atomic_write, read_file" "C11"
        testHarness -> jsonOut "Tests escaping via open_memstream" "C11"
        testHarness -> textHelpers "Tests casecmp, fuzzy_score, trim, parse_bool" "C11"

        deploymentEnvironment "Linux x86-64" {
            buildNode = deploymentNode "Developer Build Workspace" "Local Linux host running make all test." "GNU Make / GCC or Clang" {
                containerInstance buildMeta
                containerInstance testHarness
            }
            stagingNode = deploymentNode "Packaging Staging Root (DESTDIR)" "Immutable tag build in separate synapse-pkgbuilds/libsynapse-core repo." "make DESTDIR=... PREFIX=/usr install" {
                containerInstance publicHeader
                containerInstance buildMeta
            }
            targetNode = deploymentNode "Target Synapse Linux Host" "x86-64-baseline Linux runtime with Full RELRO shared object." "Linux / glibc (libc.so.6)" {
                containerInstance coreLib
            }
        }
    }

    views {
        systemContext core "SystemContext" "System context of libsynapse-core." {
            include *
            autoLayout
        }

        container core "Containers" "Repository and build containers of libsynapse-core." {
            include *
            autoLayout
        }

        component coreLib "Components" "Functional helper groups inside src/core.c." {
            include *
            autoLayout
        }

        deployment core "Linux x86-64" "Deployment" "Build, staging, and target runtime deployment of libsynapse-core." {
            include *
            autoLayout
        }
    }
}
