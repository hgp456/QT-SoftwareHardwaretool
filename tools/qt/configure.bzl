"""Repository rule that exposes a locally installed Qt 6 SDK to Bazel.

The rule uses qmake's query output, so it works with Homebrew, the Qt online
installer, distro packages and a manually extracted SDK. Set QT_ROOT or
QT_HOST_PATH when qmake is not on PATH.
"""

_QT_MODULES = [
    "QtCore",
    "QtGui",
    "QtWidgets",
    "QtSvg",
    "QtSvgWidgets",
    "QtHelp",
    "QtSql",
    "QtNetwork",
    "QtPrintSupport",
]

_MODULE_DEPS = {
    "QtCore": [],
    "QtGui": ["QtCore"],
    "QtWidgets": ["QtGui", "QtCore"],
    "QtSvg": ["QtGui", "QtCore"],
    "QtSvgWidgets": ["QtSvg", "QtWidgets", "QtGui", "QtCore"],
    "QtHelp": ["QtSql", "QtNetwork", "QtWidgets", "QtGui", "QtCore"],
    "QtSql": ["QtCore"],
    "QtNetwork": ["QtCore"],
    "QtPrintSupport": ["QtWidgets", "QtGui", "QtCore"],
}

_FRAMEWORK_DEPS = {
    "QtCore": [],
    "QtGui": ["QtCore"],
    "QtWidgets": ["QtGui", "QtCore"],
    "QtSvg": ["QtGui", "QtCore"],
    "QtSvgWidgets": ["QtSvg", "QtWidgets", "QtGui", "QtCore"],
    "QtHelp": ["QtSql", "QtNetwork", "QtWidgets", "QtGui", "QtCore"],
    "QtSql": ["QtCore"],
    "QtNetwork": ["QtCore"],
    "QtPrintSupport": ["QtWidgets", "QtGui", "QtCore"],
}


def _find_qmake(rctx):
    roots = [
        rctx.os.environ.get("QT_ROOT", ""),
        rctx.os.environ.get("QT_HOST_PATH", ""),
        rctx.os.environ.get("QTDIR", ""),
    ]
    candidates = []
    for root in roots:
        if root:
            candidates.extend([root + "/bin/qmake6", root + "/bin/qmake"])

    for name in ["qmake6", "qmake"]:
        found = rctx.which(name)
        if found:
            candidates.append(str(found))

    if "mac" in rctx.os.name.lower():
        candidates.extend([
            "/opt/homebrew/opt/qt/bin/qmake",
            "/usr/local/opt/qt/bin/qmake",
        ])
    elif "linux" in rctx.os.name.lower():
        candidates.extend([
            "/usr/lib/qt6/bin/qmake6",
            "/usr/bin/qmake6",
            "/usr/bin/qmake",
        ])
    elif "windows" in rctx.os.name.lower():
        candidates.extend([
            "C:/Qt/6.7.1/msvc2019_64/bin/qmake.exe",
            "C:/Qt/6.7.1/mingw_64/bin/qmake.exe",
        ])

    for candidate in candidates:
        if candidate and rctx.path(candidate).exists:
            return candidate

    fail("Qt 6 not found. Set QT_ROOT (or QT_HOST_PATH) to the Qt installation prefix, " +
         "or make qmake6 available on PATH.")


def _qt_repository_impl(rctx):
    qmake = _find_qmake(rctx)
    result = rctx.execute([qmake, "-query"])
    if result.return_code != 0:
        fail("qmake -query failed:\n" + result.stderr)

    query = {}
    for line in result.stdout.splitlines():
        if ":" in line:
            key, value = line.split(":", 1)
            query[key.strip()] = value.strip()

    headers = query.get("QT_INSTALL_HEADERS", "")
    libraries = query.get("QT_INSTALL_LIBS", "")
    libexecs = query.get("QT_INSTALL_LIBEXECS") or query.get("QT_INSTALL_BINS", "")

    if not headers or not libraries or not libexecs:
        fail("Qt query output is incomplete:\n" + result.stdout)

    is_macos = "mac" in rctx.os.name.lower()
    is_windows = "windows" in rctx.os.name.lower()

    rctx.file("include/.keep", "")
    if not is_macos and not is_windows:
        rctx.file("lib/.keep", "")
    for module in _QT_MODULES:
        # Homebrew/macOS ships "forwarding" headers under include/QtCore that
        # rely on Clang's framework include_next mechanism. Symlinking the
        # framework Headers directly gives Bazel a hermetic include tree.
        if is_macos:
            source = libraries + "/" + module + ".framework/Headers"
        else:
            source = headers + "/" + module
        if rctx.path(source).exists:
            rctx.symlink(source, "include/" + module)
        if not is_macos and not is_windows:
            shared = libraries + "/lib" + module + ".so"
            if rctx.path(shared).exists:
                dest = "lib/lib" + module + ".so"
                result = rctx.execute(["cp", "-L", shared, dest])
                if result.return_code != 0:
                    fail("Could not copy Qt library %s:\n%s" % (shared, result.stderr))

    for tool in ["moc", "rcc", "uic"]:
        executable = libexecs + "/" + tool
        if rctx.path(executable).exists:
            rctx.symlink(executable, "bin/" + tool)

    lines = [
        'load("@rules_cc//cc:defs.bzl", "cc_library")',
        'package(default_visibility = ["//visibility:public"])',
        "",
        'filegroup(name = "moc", srcs = ["bin/moc"])',
        'filegroup(name = "rcc", srcs = ["bin/rcc"])',
        'filegroup(name = "uic", srcs = ["bin/uic"])',
        "",
    ]

    for module in _QT_MODULES:
        if not rctx.path(headers + "/" + module).exists:
            continue

        copts = []
        if is_macos:
            copts = ["-F" + libraries]
            linkopts = [
                "-F" + libraries,
                "-framework",
                module,
            ]
            if module == "QtCore":
                linkopts.append("-Wl,-rpath," + libraries)
        elif is_windows:
            linkopts = [
                "/LIBPATH:" + libraries,
                module + ".lib",
            ]
        else:
            linkopts = [
                "-L" + libraries,
                "-l" + module,
            ]
            if module == "QtCore":
                linkopts.append("-Wl,-rpath," + libraries)

        deps = []
        for dep in _MODULE_DEPS.get(module, []):
            if rctx.path(headers + "/" + dep).exists:
                deps.append(":" + dep)

        if not is_macos and not is_windows:
            # Link the shared library as a proper Bazel input instead of a
            # bare -l flag. This keeps Qt symbols resolved with gold/lld.
            linkopts = ["-Wl,-rpath," + libraries] if module == "QtCore" else []
            lines.extend([
                "cc_library(",
                '    name = "%s",' % module,
                '    srcs = ["lib/lib%s.so"],' % module,
                '    hdrs = glob(["include/%s/**"]),' % module,
                '    includes = ["include", "include/%s"],' % module,
                '    copts = %s,' % repr(copts),
                '    linkopts = %s,' % repr(linkopts),
                '    deps = %s,' % repr(deps),
                ')',
                "",
            ])
        else:
            lines.extend([
                "cc_library(",
                '    name = "%s",' % module,
                '    hdrs = glob(["include/%s/**"]),' % module,
                '    includes = ["include", "include/%s"],' % module,
                '    copts = %s,' % repr(copts),
                '    linkopts = %s,' % repr(linkopts),
                '    deps = %s,' % repr(deps),
                ')',
                "",
            ])

    rctx.file("BUILD.bazel", "\n".join(lines))

qt_repository = repository_rule(
    implementation = _qt_repository_impl,
    environ = ["QT_ROOT", "QT_HOST_PATH", "QTDIR", "PATH"],
    local = True,
)
