#!/usr/bin/env python3
"""Calls the door over a socket, the way a BBS does, and plays it.

    tests/play.py anetarcade                 plain ANSI: all six games, a saved
                                             game, the daily, a hang-up; two
                                             callers at Paddle Battle; HD in every
                                             cell size, a screen mode without HD

HD is tested by answering the way SyncTERM 2.0 does.  Anything before the
program is run as a prefix: tests/play.py arch -x86_64 ./anetarcade"""
import atexit, glob, os, re, select, shutil, signal, socket, subprocess, sys, tempfile, time

APC, ST = b"\x1b_SyncTERM:", b"\x1b\\"
REV, VER = (b"1;333", b"RGTERM v1.17 (Linux)") if os.environ.get("PLAY_AS") == "rgterm" else (b"1;332", b"SyncTERM 1.10a") if os.environ.get("PLAY_AS") == "1.10" else (b"2;0", b"SyncTERM 2.0")      # who answers


class Call:
    def __init__(self, cmd, hd=None, name="Tester", env=None):
        self.dir = tempfile.mkdtemp(prefix="arcade-play-")
        self.cwd = self.dir
        if hd:                                        # and from a long path: OpenDoors has room for 59 characters
            self.cwd = os.path.join(self.dir, "a-folder-with-a-long-name-" * 3)
            os.mkdir(self.cwd)
        self.name = name
        self.hd, self.raw, self.new, self.held, self.files = hd, b"", b"", b"", set()
        lis = socket.create_server(("127.0.0.1", 0))
        self.s = socket.create_connection(lis.getsockname())
        door, _ = lis.accept()
        lis.close()
        with open(os.path.join(self.cwd, "door32.sys"), "w") as f:
            f.write("2\n%d\n38400\nTEST\n1\n%s\n%s\n100\n120\n1\n1\n" % (door.fileno(), name, name))
        self.p = subprocess.Popen(cmd + ["-D", "door32.sys"], cwd=self.cwd, pass_fds=(door.fileno(),),
                                  env=dict(os.environ, **(env or {})))
        door.close()

    def answer(self, d):
        """what SyncTERM 2.0 (or, without hd, a plain ANSI terminal) replies"""
        self.held += d
        out = b""
        while True:
            m = re.search(rb"\x1b\[([<>=?]?)([0-9;]*)([a-zA-Z])|\x1b_(.*?)\x1b\\", self.held, re.S)
            a = self.held.find(b"\x1b_")
            if a >= 0 and (not m or a < m.start()):
                self.held = self.held[a:]             # an APC still arriving
                break
            if not m:
                self.held = self.held[-40:]
                break
            pre, arg, end, apc = m.groups()
            self.held = self.held[m.end():]
            if end == b"n" and arg == b"6":
                out += b"\x1b[1;1R"
            elif end == b"n" and arg == b"5":
                out += b"\x1b[0n"
            elif not self.hd:
                continue
            elif end == b"c" and pre == b"":
                out += b"\x1b[=67;84;101;114;109;%sc" % REV
            elif end == b"c" and pre == b"<":
                out += b"\x1b[<0;1;2;3;4;6;7c"
            elif end == b"n" and pre == b"=" and arg == b"3":
                out += b"\x1b[=3;%d;%dn" % (self.hd[1], self.hd[0])
            elif end == b"t" and arg == b"16":
                if VER != b"SyncTERM 1.10a":               # it has no answer to this one
                    out += b"\x1b[6;%d;%dt" % (self.hd[1], self.hd[0])
            elif apc and apc.startswith(b"SyncTERM:"):
                part = apc.split(b";")
                if apc == b"SyncTERM:VER":
                    out += APC + b"VER;" + VER + ST
                elif apc == b"SyncTERM:Q;JXL":
                    out += b"\x1b[=1;1-n"
                elif apc == b"SyncTERM:Q;midi":
                    out += b"\x1b[=7;102;1n"
                elif apc == b"SyncTERM:Q;libsndfile":
                    out += b"\x1b[=7;100;1n"
                elif part[0] == b"SyncTERM:C" and part[1] == b"L":
                    have = [n for n in self.files if n == part[2]]
                    out += APC + b"C;L\n" + b"".join(n + b"\tx\n" for n in have) + ST
                elif part[0] == b"SyncTERM:C" and part[1] == b"S":
                    self.files.add(part[2])
        if out:
            self.s.sendall(out)

    def until(self, want, secs, what):
        """read until want (a regex on the text, or a function) is there"""
        end = time.time() + secs
        while time.time() < end:
            if select.select([self.s], [], [], 0.1)[0]:
                try:
                    d = self.s.recv(65536)
                except OSError:
                    d = b""
                if not d:
                    self.fail("%s: the door hung up" % what)
                self.raw += d
                assert not VER.startswith(b"RGTERM") or b"\x1bP" not in self.raw[-len(d) - 1:], "RGTerm runs a macro by itself: half a command spills on the screen"
                self.new += d
                self.answer(d)
            if want() if callable(want) else re.search(want, self.text()):
                print("  ok:", what, flush=True)
                return
        self.fail("%s: not within %d seconds" % (what, secs))

    def text(self):
        t = re.sub(rb"\x1b_.*?\x1b\\", b"", self.new, flags=re.S)
        return re.sub(r"\s+", " ", re.sub(rb"\x1b\[[0-9;?=<>]*[A-Za-z]", b" ", t).decode("cp437"))

    def key(self, k):
        self.new = b""
        self.s.sendall(k)

    def fail(self, why):
        print("FAILED:", why, "| program:", self.p.poll(), "\n last text:", self.text()[-1500:], flush=True)
        self.p.kill()
        sys.exit(1)

    def hang_up(self):
        self.s.close()
        try:
            rc = self.p.wait(20)
        except subprocess.TimeoutExpired:
            self.fail("still running 20 seconds after the caller hung up")
        if rc < 0:
            self.fail("killed by signal %d after the caller hung up" % -rc)
        print("  ok: ends after a hang-up, exit code", rc, flush=True)
        shutil.rmtree(self.dir, ignore_errors=True)

    def enter(self):
        self.until("What name goes|pick a game", 30, "the player card or the room")
        if "What name goes" in self.text():
            self.key(self.name.encode())
            time.sleep(1)
            self.key(b"\r")
            self.until("pick a game", 30, "the arcade room")

    def quit_game(self, how, what):
        self.key(b"q")
        self.until("Leave", 10, "asks before it leaves")
        self.key(how)
        self.until(what, 15, "then: " + what)


cmd = sys.argv[1:]
if not cmd:
    sys.exit(__doc__)
home = tempfile.mkdtemp(prefix="arcade-home-")          # the door keeps its data beside the program
atexit.register(shutil.rmtree, home, ignore_errors=True)
cmd[-1] = shutil.copy2(cmd[-1], home)
data = os.path.join(home, "data")
print(subprocess.run(cmd + ["--version"], check=True, capture_output=True, text=True).stdout.strip(), flush=True)

print("plain ANSI")
c = Call(cmd)
c.enter()
for key, name in ((b"1", "HOPPER"), (b"2", "STAR SWARM"), (b"4", "TURTLE BRIDGE"), (b"5", "MANHOLE"), (b"6", "DOT MUNCHER")):
    c.key(key)
    c.until(name + " .*Score", 15, name)
    time.sleep(3)
    c.key(b"w")
    c.until(lambda: len(c.new) > 300, 10, "it moves")
    c.quit_game(b"n", "")
    c.quit_game(b"y", "HALL OF FAME|pick a game")
    if "HALL OF FAME" in c.text():
        c.key(b"q")
        c.until("pick a game", 10, "the room")
c.key(b"3")
c.until("The computer", 10, "who to play at Paddle Battle")
c.key(b"1")
c.until("You against Rusty", 10, "PADDLE BATTLE")
time.sleep(2)
c.quit_game(b"y", "pick a game")
if b"\x1b_" in c.raw:
    c.fail("sent SyncTERM codes to a plain terminal")
c.key(b"6")
c.until("DOT MUNCHER", 10, "a game to save")
time.sleep(5)
c.quit_game(b"s", "Saved game")
c.key(b"6")
c.until("Go on where you left it", 10, "it's offered")
c.key(b"\r")
c.until("WELCOME BACK", 10, "it goes on")
if "Score 0000000" in c.text():
    c.fail("the saved score is gone")
c.quit_game(b"y", "HALL OF FAME")
c.key(b"t")
c.until("Nobody has played it yet", 10, "today's challenge")
c.key(b"\r")
c.until("DOT MUNCHER", 10, "it starts")
time.sleep(5)
c.quit_game(b"y", "TODAY'S CHALLENGE.*Tester")
c.key(b"\r")
time.sleep(4)
c.hang_up()
c = Call(cmd)
c.enter()
c.key(b"6")
c.until("DOT MUNCHER", 10, "another game")
time.sleep(5)
c.hang_up()
if not glob.glob(os.path.join(data, "saves", "*.sav")):
    sys.exit("FAILED: the game was not saved after a hang-up")
print("  ok: the game was saved after the hang-up")

if hasattr(signal, "SIGSTOP"):
    print("a door stuck on a dead line for a minute")
    for f in glob.glob(os.path.join(data, "saves", "*")):
        os.remove(f)
    a = Call(cmd, name="Twice")
    a.enter()
    a.key(b"6")
    a.until("DOT MUNCHER", 10, "a game")
    time.sleep(3)
    a.key(b"p")
    a.until("PAUSED", 10, "paused")
    bak = []
    while not bak:
        a.until("", 1, "...")
        time.sleep(1)
        bak = glob.glob(os.path.join(data, "saves", "*.bak"))
    a.p.send_signal(signal.SIGSTOP)
    time.sleep(50)
    os.utime(bak[0], (time.time() - 90,) * 2)
    b = Call(cmd, name="Twice")
    b.enter()
    b.key(b"6")
    b.until("Go on where you left it", 10, "the game is there in a new call")
    b.key(b"\r")
    b.until("WELCOME BACK", 10, "and goes on")
    a.p.send_signal(signal.SIGCONT)
    time.sleep(1)
    a.key(b" ")
    a.until("another call", 15, "the old one notices")
    a.hang_up()
    if glob.glob(os.path.join(data, "saves", "*.sav")):
        sys.exit("FAILED: the old session saved the game a second time")
    b.quit_game(b"y", "HALL OF FAME|pick a game")
    b.hang_up()

print("two callers at Paddle Battle")
a, b = Call(cmd, name="Alice"), Call(cmd, name="Bob")
a.enter()
b.enter()
a.key(b"3")
a.until("wait for one here", 10, "Alice chooses")
a.key(b"2")
a.until("Waiting for a friend", 10, "Alice waits")
b.until("Alice wants a game", 15, "Bob sees it in the room")
b.key(b"3")
b.until("Join Alice", 10, "Bob can join")
b.key(b"2")
b.until("PADDLE BATTLE", 10, "Bob is in")
a.until("PADDLE BATTLE.*Bob", 10, "Alice plays Bob")
a.until(lambda: len(a.new) > 2000, 15, "Alice's screen moves")
b.key(b"")
b.until(lambda: len(b.new) > 1000, 15, "Bob's screen moves")
a.hang_up()
b.until("Alice", 25, "Bob is told Alice is gone")
b.hang_up()

for cell in () if VER == b"SyncTERM 1.10a" else ((8, 16), (9, 16), (8, 14), (8, 8)):      # there HD is only for who picks it
    print("HD, %dx%d characters" % cell)
    c = Call(cmd, hd=cell, name="Hd%d%d" % cell)
    c.enter()
    if VER == b"SyncTERM 1.10a":                       # it has no MIDI
        c.until(lambda: time.sleep(3) or True, 9, "no music, and none sent")
        if b"QueueMIDI" in c.raw: sys.exit("FAILED: music sent to a SyncTERM 1.10")
    else:
        c.until(lambda: re.search(rb"QueueMIDI;", c.raw), 30, "with music")
    c.key(b"1")
    c.until(lambda: b"SyncTERM:P;" in c.new and "HOPPER" in c.text(), 60, "Hopper in pictures")
    if b"LoadPBM" not in c.raw:
        c.fail("no mask sent: SyncTERM ignores a JXL's alpha")
    c.hang_up()
print("a screen mode without HD")
c = Call(cmd, hd=(16, 16), name="Big")
c.enter()
c.key(b"\x1b[<35;20;10M")
c.until("Alien squadrons", 10, "the cabinet under the mouse lights up")
for x in (21, 22, 23):
    c.key(b"\x1b[<35;%d;10M" % x)
    end = time.time() + 1
    c.until(lambda: time.time() > end, 5, "the mouse moves on")
    if b"\x1b[2J" in c.new:
        c.fail("the mouse makes the whole room be drawn again")
c.key(b"1")
c.until("HOPPER", 20, "Hopper")
if b"SyncTERM:P;" in c.raw:
    c.fail("sent HD pictures anyway")
c.hang_up()
print("all passed")
