load("@rules_cc//cc:defs.bzl", "cc_import", "cc_library")

package(default_visibility = ["//visibility:public"])

cc_library(
    name = "headers",
    hdrs = glob(["include/**"]),
    includes = ["include"],
)

cc_import(
    name = "system_lib",
    shared_library = "lib/libsfml-system.dylib",
)

cc_import(
    name = "window_lib",
    shared_library = "lib/libsfml-window.dylib",
)

cc_import(
    name = "graphics_lib",
    shared_library = "lib/libsfml-graphics.dylib",
)

cc_import(
    name = "audio_lib",
    shared_library = "lib/libsfml-audio.dylib",
)

cc_import(
    name = "network_lib",
    shared_library = "lib/libsfml-network.dylib",
)

cc_library(
    name = "system",
    deps = [
        ":headers",
        ":system_lib",
    ],
)

cc_library(
    name = "window",
    deps = [
        ":system",
        ":window_lib",
    ],
)

cc_library(
    name = "graphics",
    deps = [
        ":graphics_lib",
        ":system",
        ":window",
    ],
)

cc_library(
    name = "audio",
    deps = [
        ":audio_lib",
        ":system",
    ],
)

cc_library(
    name = "network",
    deps = [
        ":network_lib",
        ":system",
    ],
)
