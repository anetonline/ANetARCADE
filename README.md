# A-Net Arcade 2.0

**Six arcade games in one door, for BBS systems** - by StingRay, A-Net Online BBS

![The arcade room](docs/images/room.png)

| | |
|---|---|
| ![Hopper](docs/images/hopper.png) | ![Star Swarm](docs/images/swarm.png) |
| **Hopper** - five frogs, a busy road, a river | **Star Swarm** - alien squadrons that dive |
| ![Paddle Battle](docs/images/paddle.png) | ![Turtle Bridge](docs/images/bridge.png) |
| **Paddle Battle** - eight computer players, or a friend on another node | **Turtle Bridge** - parcels over the backs of diving turtles |
| ![Manhole](docs/images/manhole.png) | ![Dot Muncher](docs/images/muncher.png) |
| **Manhole** - four holes, one cover | **Dot Muncher** - four mazes, four spooks |

- **HD pictures, music and sounds** in SyncTERM and RGTerm (HD from
  SyncTERM 1.10, music from 2.0). 24-bit and 256-color
  displays in half blocks, and 16-color ANSI for every other terminal.
- Keyboard, **mouse** and **gamepad**, in the menus too.
- **Saved games**, one for each cabinet; a dropped call saves by itself.
- **A daily challenge** in every game, the same for everybody on every BBS.
- **Two players** between nodes in Paddle Battle.
- Hall of Fame for your BBS beside the **InterBBS scores** of all of them, high
  score files for your menus, and chat with callers of other A-Net games.
- Easy, Medium and Hard. Every game keeps getting harder.
- Only what changes is sent, and a slow line gets fewer frames, not lag.
- Built on [OpenDoors](https://github.com/RealDeuce/OpenDoors): DOOR32.SYS and
  every other drop file OpenDoors understands. Windows 32- and 64-bit, Linux
  x86-64, Raspberry Pi (ARM64), FreeBSD and macOS.

## Installing

Get the file for your system from the
[releases](https://github.com/anetonline/ANetARCADE/releases) and unzip it. On
Linux and the Pi run `bash INSTALL-LINUX.sh`, on Windows `ANetARCADE-SETUP.exe`.
[docs/INSTALL.txt](docs/INSTALL.txt) has the settings for Synchronet, Mystic,
ENiGMA and others.

**Upgrading from 1.x:** install over it, or run `ANetARCADE-UPDATE`. Player cards,
scores, settings and credentials are kept.

| Document | For |
|---|---|
| [INSTALL.txt](docs/INSTALL.txt) | setting up the door on your BBS |
| [SYSOP-GUIDE.txt](docs/SYSOP-GUIDE.txt) | settings, files, scores |
| [PLAYING.txt](docs/PLAYING.txt) | players: the games and the keys |
| [INTERBBS-SCORES.txt](docs/INTERBBS-SCORES.txt), [SHARED-CHAT.txt](docs/SHARED-CHAT.txt) | sharing with other BBSes |
| [ONLINE-UPDATES.txt](docs/ONLINE-UPDATES.txt) | the updater |
| [RELEASE-NOTES.txt](docs/RELEASE-NOTES.txt) | what's new |
| [BUILDING.md](docs/BUILDING.md) | building from source |

Never commit credential JSON files, player data, shared secrets, or private
signing keys.

## Credits

A-Net Arcade and the first Synchronet JavaScript games: StingRay / Jerry Reed,
A-Net Online BBS. OpenDoors: Brian Pirie, Deuce and contributors, under the GNU
LGPL 2.1 (`docs/OPENDOORS-LICENSE.txt`); the source it was built with is in this
repository. All art, music and sounds were made for this arcade.
