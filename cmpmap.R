# Map of two gpx tracks, showing where they meet, or their closest points.
# Usage: Rscript cmpmap.R a.gpx b.gpx [out.png] [tolerance in metres]
args <- commandArgs(trailingOnly=TRUE)
if (length(args) < 2) stop("Usage: Rscript cmpmap.R a.gpx b.gpx [out.png] [tolerance in metres]")
nm  <- sub("\\.gpx$", "", basename(args[1:2]))
out <- if (length(args) > 2) args[3] else paste0(nm[1], "_vs_", nm[2], ".png")
tol <- if (length(args) > 3) args[4] else "25"
if (grepl("\\.gpx$", out)) stop("output name is a gpx file: ", out)

lines <- system2("./gpcmp", c("-p", "-t", shQuote(tol), shQuote(args[1:2])), stdout=TRUE)
if (!is.null(attr(lines, "status"))) stop("gpcmp failed")
d <- read.table(text=lines, col.names=c("what", "la", "lo", "brk"))
part <- function(w) d[d$what == w, ]

cols <- c("#1757ac", "#e0681a")
ink <- "#333333"
png(out, width=1500, height=1500, res=170, type="cairo")
par(mar=c(4.5, 5.5, 5.5, 1), mgp=c(4, 1, 0), las=1, col.axis=ink, col.lab=ink)
plot(d$lo, d$la, type="n", asp=1/cos(mean(range(d$la))*pi/180), axes=FALSE,
     xlab="", ylab="Latitude")
title(xlab="Longitude", line=3)
axis(1, col=NA, col.ticks="#999999")
axis(2, col=NA, col.ticks="#999999")
for (i in 1:2) {
  p <- part(c("A", "B")[i])
  # A is drawn wide so that it still shows underneath B on shared roads
  for (s in split(p, cumsum(p$brk))) lines(s$lo, s$la, col=cols[i], lwd=c(6, 2)[i])
}
x <- part("X"); n <- part("N"); s <- part("S"); cl <- part("C")
points(x$lo, x$la, pch=21, bg="white", col=ink, cex=1.6, lwd=2)
points(n$lo, n$la, pch=24, bg="white", col=ink, cex=1.4, lwd=2)
none <- nrow(x) + nrow(n) + nrow(s) == 0
if (none) {
  lines(cl$lo, cl$la, col=ink, lty=3, lwd=2)
  points(cl$lo, cl$la, pch=21, bg="white", col=ink, cex=1.4, lwd=2)
}
title(main=paste(nm, collapse=" and "), adj=0, line=3.8, col.main=ink)
sub <- if (none) "They never meet. Dotted line: closest points" else
  sprintf("%d shared stretches, %d simple crossings (circles), %d close passes (triangles)",
          nrow(s), nrow(x), nrow(n))
mtext(sub, adj=0, line=2.4, cex=0.85, col=ink)
legend("topleft", inset=c(0, -0.075), legend=nm, col=cols, lwd=c(6, 2), horiz=TRUE, bty="n",
       xpd=TRUE, text.col=ink, cex=0.85)
invisible(dev.off())
cat("wrote", out, "\n")
