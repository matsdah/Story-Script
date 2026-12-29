# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

StoryScript is a visual-novel DSL: a Flex/Bison **compiler** turns a `.story` file into `.build/story.json`, and a Raylib **player** runs that JSON. The README (in Spanish) has the full language reference and the JSON schema.

## Commands

Everything needs Linux, WSL or Docker (GCC, AddressSanitizer, Raylib). On Windows, start the dev container first and run the scripts inside it:

```bash
docker compose run --rm compiler
```

The scripts are committed without the executable bit, so on a fresh Linux checkout run `chmod u+x --recursive src/main/bash` first (CI does the same).

```bash
src/main/bash/build.sh                      # clean build of both binaries (wipes .build/ and the generated sources)
src/main/bash/test.sh                       # full suite
src/main/bash/run.sh examples/demo.story    # compile a story to .build/story.json
src/main/bash/play.sh                       # play .build/story.json (uses xvfb-run when DISPLAY is unset)
```

Run a single test, and check its exit code (`0` = accepted):

```bash
src/main/bash/run.sh src/test/c/accept/01-linear-scene; echo $?
```

`test.sh` discards compiler output, so rerun a failing case this way to see the error. `LOGGING_LEVEL=ALL` traces every token and grammar action, and is the default inside the container; set `LOGGING_LEVEL=ERROR` to see only errors. `LOG_IGNORED_LEXEMES=false` removes whitespace and comments from the trace.

There is no linter and no unit-test framework. `origin` is the StoryScript fork and `upstream` is the original course template; `gh` may resolve to upstream, so pass `-R matsdah/StoryScript`.

## Architecture

### Two programs that share only the JSON

`CMakeLists.txt` defines `Flex-Bison-Compiler` and `Flex-Bison-Player`, with no source files in common. `player/runtime/StoryLoader.h` declares its own `Expression`, `Condition`, `Statement`, `STMT_*`, `CMP_*` and so on, with the same names as `frontend/syntactic-analysis/AbstractSyntaxTree.h` but different layouts. Never include both headers in one file. The contract between them is what `Generator.c` writes and `StoryLoader.c` parses.

### Compiler flow

`EntryPoint.c` runs syntactic analysis, then semantic analysis, then the generator.

- **The lexer drives the parser.** This is a Bison *push* parser: each rule in `FlexPatterns.l` calls an action in `FlexActions.c`, which builds a token and pushes it through `pushToken`. The action returns a `CompilationStatus`, and `Frontend.c` loops while it is `IN_PROGRESS`.
- **`load "file";` is handled entirely in the lexer**, by stacking input buffers. The parser never sees it. Paths resolve against the working directory (the repo root when using the scripts), not the including file.
- **Source comes from stdin.** The path argument is only recorded as `meta.source`.
- **Semantic analysis** collects all declarations and every variable set anywhere, then validates. Forward references are therefore valid, and so is reading a variable that is only set in another scene.
- **Modules** follow one pattern: static state, an `initializeXModule()` that returns a destructor, and teardown in reverse order from `EntryPoint.c`.

### AST memory ownership

AST constructors copy the strings they receive, so grammar actions `free($n)` each string token after using it. Child nodes are owned by their parent. New semantic types need a `%destructor` in `BisonGrammar.y`. Both binaries are built with AddressSanitizer, so a leak makes the process exit non-zero and an accept test fail.

### Player engine

`Engine.c` runs a stack of `(StatementList, current Statement)` contexts, up to `ENGINE_MAX_CONTEXTS` (64). `if` and `choice` push the chosen block; `goto` clears the stack and pushes the target scene. `_stepNext` runs instant statements recursively until it reaches a dialogue or choice (waits for input) or the story ends.

`player/view/` draws everything and never changes story state. `StoryView.c` lays out a 1280x720 canvas scaled to the window; `TextLayout.c` wraps text. The palette, sizes and timings are constants at the top of `StoryView.c`. The title screen shows the first scene's name, because the language has no title. Detect image changes with `Engine_getBackgroundId`/`Engine_getSpriteId`, not texture ids, which OpenGL recycles.

`F5`/`F9` save and load `.build/save.json`. The save stores context pointers as string paths such as `scene:<name>/stmt:<i>/then`, and is refused if `meta.source` differs. The path encoding only covers blocks one level below a scene, so deeper nesting is not restored correctly. It also breaks for an `if` or `choice` at statement index 10 or later in a scene. `examples/demo.story` stays within both limits.

### Adding a language construct

Touch each layer, in this order:

1. `FlexPatterns.l`, plus the `%token` in `BisonGrammar.y`
2. `AbstractSyntaxTree.{h,c}`: node, constructor and destructor
3. `BisonGrammar.y` and `BisonActions.{h,c}`
4. `SemanticAnalyzer.c`: `_validateStatements`, and `_collectSetVariables` if it has nested blocks
5. `Generator.c`
6. `StoryLoader.{h,c}`: parse, clone and free, plus path encoding if it has nested blocks
7. `_stepStatement` in `Engine.c`
8. Accept/reject tests, `examples/demo.story` (meant to use every construct) and the README

## Gotchas

- New `.c` files must be added to the matching `add_executable` block in `CMakeLists.txt`.
- `FlexScanner.*` and `BisonParser.*` are generated and gitignored. Edit the `.l` and `.y` files instead.
- Do not change the `%define` directives in `BisonGrammar.y`; `Frontend.c` depends on the pure push interface.
- The compiler writes to the relative path `.build/story.json`, so run it from the repo root. If it cannot open that file it logs an error but still exits `0`.
- Asset paths in a story are relative to `.build/`, so files in the repo need a `../` prefix.
- Asset kinds are not checked: `play music` on an image compiles.
- Expressions are integer-only and have no unary minus. The README lists `-3` as a literal, but the grammar rejects it; write `0 - 3`.
- `test.sh` plays `accept/06-graphics` with no input. That story must stay free of dialogue and choices, or the suite hangs.
- `accept/11-cross-file-assets` is loaded by `accept/12-cross-file-access`; keep the two in sync.
- In the player, call `InitWindow` before `Engine_create` (textures need a GL context), and `Engine_destroy` before `CloseAudioDevice` and `CloseWindow`.
- `StoryView_destroy` must also run before `CloseWindow`. The player finds its font in `fonts/` next to the binary; CMake copies it from `src/main/resources/fonts`.
- LeakSanitizer makes the player exit `1` where `libpulse` is installed but no audio server runs. The leak is in `libpulse`, and the dev image does not have it.
- Art and sound are generated by `make_*.py` in `src/test/assets/{img,audio}` (the image scripts need Pillow). `generate_test_assets.py` is older and overwrites `character.png` with a placeholder.
- `backend/domain-specific/Calculator.c` is left over from the template and is not compiled.
- The commented-out `yy_delete_buffer` in `Frontend.c` is deliberate: enabling it causes a double free.
