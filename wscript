#
# The build rules for bussin. The watch app is C, in src/c.
# The phone code is TypeScript, in src/pkjs.
#
import json

top = "."
out = "build"

# The phone code is TypeScript
# tsc writes the JavaScript here, and the SDK bundles it with webpack
PKJS_OUT = "build/pkjs-ts"

# The settings that src/pkjs/env.ts gets from .env.
ENV_KEYS = ["OBA_BASE", "OBA_KEY"]


def options(ctx):
    ctx.load("pebble_sdk")


def configure(ctx):
    ctx.load("pebble_sdk")


def write_env_ts(ctx):
    """Writes .env (or .env.example on a fresh clone) to src/pkjs/env.ts."""
    env = {}
    node = ctx.path.find_node(".env") or ctx.path.find_node(".env.example")
    if node:
        for line in node.read().splitlines():
            line = line.strip()
            if line and not line.startswith("#") and "=" in line:
                key, value = line.split("=", 1)
                env[key.strip()] = value.strip()
    missing = [key for key in ENV_KEYS if not env.get(key)]

    if missing:
        ctx.fatal("Set {} in .env. See .env.example.".format(", ".join(missing)))

    lines = ["// Generated from .env by wscript. Do not edit."]
    for key in ENV_KEYS:
        lines.append("export const {}: string = {};".format(key, json.dumps(env[key])))
    ctx.path.make_node("src/pkjs/env.ts").write("\n".join(lines) + "\n")


def compile_pkjs(ctx):
    """Compiles src/pkjs/*.ts to PKJS_OUT. A type error stops the build."""
    # Use the TypeScript from package.json, not a tsc from the PATH.
    tsc = ctx.path.find_node("node_modules/.bin/tsc")

    if not tsc:
        ctx.fatal("node_modules/.bin/tsc is missing. Run `npm install`.")

    if ctx.exec_command([tsc.abspath(), "-p", "src/pkjs"], cwd=ctx.path.abspath()) != 0:
        ctx.fatal("tsc failed for src/pkjs. Read the errors above.")


def build(ctx):
    write_env_ts(ctx)
    compile_pkjs(ctx)
    ctx.load("pebble_sdk")

    binaries = []
    cached_env = ctx.env

    for platform in ctx.env.TARGET_PLATFORMS:
        ctx.env = ctx.all_envs[platform]
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf = "{}/pebble-app.elf".format(ctx.env.BUILD_DIR)
        ctx.pbl_build(
            source=ctx.path.ant_glob("src/c/**/*.c"), target=app_elf, bin_type="app"
        )
        binaries.append({"platform": platform, "app_elf": app_elf})
    ctx.env = cached_env

    ctx.set_group("bundle")
    ctx.pbl_bundle(
        binaries=binaries,
        js=ctx.path.find_node(PKJS_OUT).ant_glob("**/*.js"),
        js_entry_file=PKJS_OUT + "/index.js",
    )
