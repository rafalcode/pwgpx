# Checks gpchar and gpcmp on made-up tracks whose answer is known. Run with: make test
import math, os, random, subprocess, sys, tempfile

LA, LO = 53.3, -6.2
KY = 6371000 * math.pi / 180
KX = KY * math.cos(math.radians(LA))
tmp = tempfile.TemporaryDirectory()
random.seed(1)

def write(name, segs, noise=3):
    """segs: list of lists of corner points in metres. A point every 10 m, with gps noise."""
    f = os.path.join(tmp.name, name + ".gpx")
    with open(f, "w") as o:
        o.write('<gpx xmlns="http://www.topografix.com/GPX/1/1"><trk>')
        for c in segs:
            o.write("<trkseg>")
            for (x0, y0), (x1, y1) in zip(c, c[1:]):
                n = max(1, int(math.hypot(x1 - x0, y1 - y0) / 10))
                for i in range(n):
                    x = x0 + (x1 - x0) * i / n + random.gauss(0, noise)
                    y = y0 + (y1 - y0) * i / n + random.gauss(0, noise)
                    o.write(f'<trkpt lat="{LA + y / KY:.7f}" lon="{LO + x / KX:.7f}"/>')
            x, y = c[-1]
            o.write(f'<trkpt lat="{LA + y / KY:.7f}" lon="{LO + x / KX:.7f}"/></trkseg>')
        o.write("</trk></gpx>")
    return f

def run(*a):
    return subprocess.run(a, capture_output=True, text=True, check=True).stdout

bad = 0
def check(name, out, *want):
    global bad
    ok = all(w in out for w in want)
    bad += not ok
    print("ok  " if ok else "FAIL", name)
    if not ok:
        print("  wanted", want, "in:\n" + out)

sq = [(0, 0), (500, 0), (500, 500), (0, 500)]           # 2 km round
line = [(0, 0), (1500, 200), (3000, 0)]
stand = [(1500 + random.gauss(0, 4), 200 + random.gauss(0, 4)) for _ in range(300)]

def char(name, corners, *want, **k):
    check(name, run("./gpchar", write(name, [corners], **k)), *want)

char("one_way", line, "verdict:    one-way\n")
char("single_loop", sq + [(0, 0)], "verdict:    single loop\n")
char("laps_5", sq * 5 + [(0, 0)], "laps, about 5.0 of 2.")
char("laps_2_5", sq * 2 + sq[:3], "laps, about 2.5 of 2.")
char("down_and_back", line + line[::-1], "verdict:    down-and-back, turning at about 3.")
char("round_trips_3", (line + line[-2:0:-1]) * 3 + [(0, 0)], "repeated down-and-back, about 3.0 round trips of 6.")
char("lollipop", [(-1500, 0)] + sq + [(0, 0), (-1500, 0)], "verdict:    loop, partly down-and-back\n")
char("laps_with_commute", [(-1500, 0)] + sq * 4 + [(0, 0), (-1500, 0)], "laps, about 4.0 of 2.", "retraced")
char("figure_of_eight", [(0, 0), (500, 500), (500, 0), (0, 500), (0, 0)], "verdict:    single loop\n")
char("one_way_with_long_stop", line[:2] + stand + line[2:], "verdict:    one-way\n", noise=0)

def cmp(name, a, b, *want, **k):
    check(name, run("./gpcmp", write("A", a, **k), write("B", b, **k)), *want)

we, sn = [[(-1000, 0), (1000, 0)]], [[(300, -800), (300, 700)]]
cmp("cross_once", we, sn, "cross:    yes", "closest:  0.0 m", "A at 1.30 km", "B at 0.80 km",
    "0 shared", "1 simple", noise=0)
cmp("cross_twice", we, [[(-500, -800), (0, 800), (500, -800)]], "0 shared", "2 simple")
cmp("parallel_400m", we, [[(-1000, 400), (1000, 400)]], "cross:    no\n", "closest:  400.0 m", noise=0)
cmp("near_miss_15m", we, [[(300, 700), (300, 15)]], "cross:    no, but", "closest:  15.0 m", "1 close", noise=0)
cmp("shared_road", [[(-1000, 500), (-500, 0), (500, 0), (1000, 500)]],
    [[(-1000, -500), (-500, 0), (500, 0), (1000, -500)]], "1 shared", "0 simple")
# the gap between two track segments must not count as a crossing
cmp("gap_in_track", [[(-1000, 0), (0, 0)], [(600, 0), (1000, 0)]], sn, "cross:    no\n", "closest:  300.0 m", noise=0)

sys.exit(f"{bad} failed" if bad else 0)
