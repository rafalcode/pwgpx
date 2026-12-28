Pair wise graphs of gpx files


# What's point?
gpx files are sequence and if you pwirewise comapre points 1 and 3 (say, as in, skiping point 2) it's the line-of-sight distance
which is not relevant for trivial analyses. True, but ... it could be relevant for more complicated scenarios.

# gp1.c
the first prototype. The output format is poor though

# gp2.c
I decide to for a concise output format which is actually has hte distance mat reverse, so that the first two
elements of a row are the line-of-sight distances from that point to the last and second-last points of the track.
The last element of a row is the distance to the very next point, i.e. distance really covered.
Distances in gp1 and gp2 are in degrees, not metres.

# gp3.cpp
Distances in metres (haversine). The track is resampled to 500 equally spaced points (or give a number as
second argument), so big recordings are fine. Prints the full matrix, with distance along the route as first column.

# heat.R
Draws gp3's matrix as a heatmap:

    make seafieldcres.png

Both axes are distance along the route, and dark means the two points are close together.
- the diagonal is each point against itself, so always dark
- dark lines parallel to the diagonal: the same stretch covered again in the same direction (laps)
- dark lines perpendicular to the diagonal: the same stretch covered in the opposite direction (out and back)
- dark top-left and bottom-right corners: the route finishes where it started

# gpchar.cpp
Says what sort of route a track is: laps (how many, how long), down-and-back (where it turns), single loop,
one-way, or a mixture. Takes several files at once.

    make gpchar
    ./gpchar *.gpx

A stretch counts as covered again if the route comes back within 25 m of it. Change that with e.g. `-t 40`.

# gpcmp.cpp
Do two tracks cross, and where are they closest? Lists shared stretches, simple crossings and close passes.

    make gpcmp
    ./gpcmp a.gpx b.gpx

Distances and stretches are measured along the first file, so swapping the files gives slightly different numbers.
It compares places only, not times. `-t` works here too.

# cmpmap.R
Map of the two tracks and where they meet (needs gpcmp built):

    Rscript cmpmap.R a.gpx b.gpx

`make test` checks gpchar and gpcmp on made-up tracks with known answers (needs python3).
