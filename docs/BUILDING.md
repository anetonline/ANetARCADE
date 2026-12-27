# Building A-Net Arcade

C99 with CMake. OpenDoors is in `third_party/OpenDoors` (with two fixes, already
applied: `patches/opendoors-telnet-cr.patch` and `patches/opendoors-send-stall.patch`) and is built along.

    cmake -S . -B build && cmake --build build

## A release, from Linux

    util/build_all.sh       Linux x64, Pi ARM64, Windows x86 and x64
    util/make_release.sh    installers, source, into releases/anetarcade_v<version>/

This needs `gcc`, `gcc-aarch64-linux-gnu`, `gcc-mingw-w64`, `cmake`, `zip` and
Python 3. The version is in `src/version.h`.

The FreeBSD and macOS programs are built and played by GitHub
(`.github/workflows/build.yml`). To package them too, before `make_release.sh`:

    gh run download RUN_ID -n anetarcade-freebsd -D build-freebsd
    gh run download RUN_ID -n anetarcade-macos -D build-macos

The files in the release's `updates/` folder are for the online updater. They are
published, and signed, with A-Net Hub Control; use a higher version each time.

## Tests

    cmake -S . -B build-test -DAA_TESTING=ON && cmake --build build-test
    ctest --test-dir build-test --output-on-failure    robots play each game
    tests/play.py build-static/anetarcade              plays it over a socket, like a BBS
    tests/test_update_workflow.py                      the installer and the updater
    tests/test_scores.py DRIVER scorehub.py            the scores, against a hub

DRIVER is `tests/score_driver.c`, compiled with `-Isrc -Ishared-chat`, the OpenDoors
headers and `-lpthread`.

## Things that matter

- Windows must link `OpenDoors::StaticConsole` (CMakeLists.txt does).
- A game is rules alone (`hopper.c`), stepped 30 times a second; what's on the
  screen is apart (`hopper_view.c`). The rules' struct holds everything about a
  game and no pointers: it is the saved game. Raise `SAVE_VERSION` in `src/saves.h`
  when one changes.
- In the rules every random number comes from the game's own seed, set again for
  each level. The daily challenge depends on that.
- The hub IDs in `shared-chat/scores.c` are the names from 1.x. Changing them
  would lose the old scores.

## Art, music, sounds

Made by the scripts in `tools/`, with the results in `src/`; a normal build doesn't
need them. `make_art.py`, `make_mazes.py`, `make_music.py` and `make_sounds.py` need
Python 3 with NumPy and Pillow, and the art `cjxl` from libjxl.
