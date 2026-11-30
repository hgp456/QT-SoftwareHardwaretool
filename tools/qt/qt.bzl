"""Small Qt helpers for Bazel: moc and rcc generation without rules_qt."""

def qt_moc(name, hdr):
    """Generate moc_<header>.cpp for a Q_OBJECT header."""
    out = "moc_" + hdr.replace("/", "_").replace("\\", "_").replace(".h", ".cpp")
    native.genrule(
        name = name,
        srcs = [hdr],
        outs = [out],
        cmd = (
            "MOC=$(location @qt//:moc); " +
            "QTROOT=$$(cd \"$$(dirname \"$$MOC\")/..\" && pwd); " +
            "$$MOC $(location %s) -o $@ " % hdr +
            "-I$$QTROOT/include -I$$QTROOT/include/QtCore " +
            "-I$$QTROOT/include/QtGui -I$$QTROOT/include/QtWidgets " +
            "-Iui -Icore/include"
        ),
        tools = ["@qt//:moc"],
        visibility = ["//visibility:public"],
    )

def qt_rcc(name, qrc, srcs):
    """Compile a .qrc file into a C++ translation unit."""
    native.genrule(
        name = name,
        srcs = [qrc] + srcs,
        outs = ["qrc_" + name + ".cpp"],
        cmd = (
            "RCC=$(location @qt//:rcc); " +
            "$$RCC --name embedded_resources $(location %s) -o $@" % qrc
        ),
        tools = ["@qt//:rcc"],
        visibility = ["//visibility:public"],
    )
