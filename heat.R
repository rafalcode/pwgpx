# Heatmap of pairwise line-of-sight distances along a gpx track.
# Usage: Rscript heat.R track.gpx [out.png] [number of points]
args <- commandArgs(trailingOnly=TRUE)
if (length(args) < 1) stop("Usage: Rscript heat.R track.gpx [out.png] [number of points]")
gpx <- args[1]
out <- if (length(args) > 1) args[2] else sub("\\.gpx$", ".png", gpx)
n   <- if (length(args) > 2) args[3] else "500"
if (out == gpx) stop("output would overwrite the input: ", gpx)

lines <- system2("./gp3", c(shQuote(gpx), shQuote(n)), stdout=TRUE)
if (!is.null(attr(lines, "status"))) stop("gp3 failed on ", gpx)

ishdr <- startsWith(lines, "#")
total <- as.numeric(sub("# total_m ", "", grep("^# total_m ", lines, value=TRUE)))
m <- as.matrix(read.table(text=lines[!ishdr]))
# points are equally spaced; rebuild the axis as the printed one is rounded
along <- seq(0, total, length.out=nrow(m))
d <- unname(m[, -1])

# km for long routes, metres for short ones
unit <- if (total >= 2000) "km" else "m"
if (unit == "km") { along <- along/1000; d <- d/1000 }

# one hue: dark = close together, light = far apart
pal <- colorRampPalette(c("#0e3d7e", "#1757ac", "#2370cd", "#338ced",
                          "#6aabf1", "#9dc8f7", "#cce3fd"), space="Lab")(256)
ink <- "#333333"
top <- max(d)

png(out, width=1500, height=1350, res=170, type="cairo")
layout(matrix(1:2, 1), widths=c(6, 1.15))
par(mar=c(4.5, 4.5, 4, 0.5), pty="s", col.axis=ink, col.lab=ink, las=1)
image(along, along, d, col=pal, zlim=c(0, top), useRaster=TRUE, axes=FALSE,
      xlab=sprintf("Distance along route (%s)", unit),
      ylab=sprintf("Distance along route (%s)", unit))
axis(1, col=NA, col.ticks="#999999")
axis(2, col=NA, col.ticks="#999999")
title(main=sub("\\.gpx$", "", basename(gpx)), adj=0, line=2.2, col.main=ink)
mtext(sprintf("%s long. Dark: the two points are close together",
              if (unit == "km") sprintf("%.1f km", total/1000) else sprintf("%.0f m", total)),
      adj=0, line=0.8, cex=0.85, col=ink)

# colour key
par(mar=c(9, 0.5, 8.5, 3.8), pty="m")
key <- seq(0, top, length.out=256)
image(1, key, matrix(key, 1), col=pal, axes=FALSE, xlab="", ylab="", useRaster=TRUE)
axis(4, col=NA, col.ticks="#999999")
mtext(sprintf("Apart (%s)", unit), side=3, line=0.6, cex=0.8, col=ink)
invisible(dev.off())
cat("wrote", out, "\n")
