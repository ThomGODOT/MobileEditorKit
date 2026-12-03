#!/usr/bin/env python
env = SConscript("godot-cpp/SConstruct", {"api_version": "4.7"})
env.Append(CPPPATH=["src/"])
sources = Glob("src/*.cpp")

target_path = "demo/addons/mobile_editor_kit/bin/libmobile_editor_kit.{}.{}.{}{}".format(
    env["platform"],
    env["target"],
    env["arch"],
    env["SHLIBSUFFIX"],
)

library = env.SharedLibrary(target_path, source=sources)
Default(library)
