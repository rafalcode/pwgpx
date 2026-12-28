// gpcmp: do two gpx tracks cross, and where are they closest?
//
// Works on the lines between recorded points, not just the points themselves.
// Two recordings of the same road criss-cross constantly because of gps error, so
// everything within the tolerance is grouped into "meetings" instead of listing each one.
#include "gpx.h"
using namespace std;

struct Seg { XY a, b; double s; }; // s: distance along route at a

struct Track {
    vector<Pt> raw;
    vector<Seg> seg;
};

void makeSegs(Track& t, const Flat& fl)
{
    double s=0;
    for (size_t i = 0; i < t.raw.size(); ++i) {
        XY b= fl.to(t.raw[i].la, t.raw[i].lo);
        if (i && !t.raw[i].brk) {
            XY a= fl.to(t.raw[i-1].la, t.raw[i-1].lo);
            t.seg.push_back({a, b, s});
            s += dist(a, b);
        }
    }
}

// nearest point of segment to p, as fraction along it
double nearest(XY p, const Seg& g)
{
    double x=g.b.x-g.a.x, y=g.b.y-g.a.y, l=x*x+y*y;
    if (l <= 0) return 0;
    return max(0., min(1., ((p.x-g.a.x)*x+(p.y-g.a.y)*y)/l));
}
XY at(const Seg& g, double f) { return {g.a.x+f*(g.b.x-g.a.x), g.a.y+f*(g.b.y-g.a.y)}; }

// do the segments intersect? f and h are the fractions along each
bool intersect(const Seg& g, const Seg& k, double& f, double& h)
{
    double rx=g.b.x-g.a.x, ry=g.b.y-g.a.y, sx=k.b.x-k.a.x, sy=k.b.y-k.a.y;
    double den= rx*sy-ry*sx;
    if (den == 0) return false;
    double qx=k.a.x-g.a.x, qy=k.a.y-g.a.y;
    f= (qx*sy-qy*sx)/den;
    h= (qx*ry-qy*rx)/den;
    return f>=0 && f<=1 && h>=0 && h<=1;
}

// lower bound of the distance between two segments, from their bounding boxes
double boxGap(const Seg& g, const Seg& k)
{
    double dx= max(min(g.a.x,g.b.x)-max(k.a.x,k.b.x), min(k.a.x,k.b.x)-max(g.a.x,g.b.x));
    double dy= max(min(g.a.y,g.b.y)-max(k.a.y,k.b.y), min(k.a.y,k.b.y)-max(g.a.y,g.b.y));
    return max(0., max(dx, dy));
}

struct Meet { double from, to, best, sa, sb; XY p; bool cross; };

int main(int argc, char** argv)
{
    double tol=25;
    bool plot=false; // -p: output for cmpmap.R
    int a=1;
    for (; a < argc && argv[a][0]=='-'; ++a) {
        if (!strcmp(argv[a], "-p")) plot=true;
        else if (!strcmp(argv[a], "-t") && a+1 < argc) tol= readTol(argv[++a]);
        else { a=argc; break; }
    }
    if (argc-a != 2) {
        cerr << "Usage: " << argv[0] << " [-t tolerance in metres, default 25] <gpx file A> <gpx file B>" << endl;
        return 1;
    }
    const char* fn[2]= {argv[a], argv[a+1]};
    Track t[2];
    double la=0;
    for (int i = 0; i < 2; ++i) {
        t[i].raw= readTrack(fn[i]);
        double m=0;
        for (auto& p : t[i].raw) m += p.la;
        la += m/max<size_t>(1, t[i].raw.size())/2;
    }
    if (t[0].raw.empty() || t[1].raw.empty()) {
        cerr << "Error: no track points in " << fn[t[0].raw.empty() ? 0 : 1] << endl;
        return 1;
    }
    Flat fl(la, t[0].raw[0].lo);
    for (auto& x : t) {
        makeSegs(x, fl);
        if (x.seg.empty()) {
            cerr << "Error: need at least 2 joined track points in each file" << endl;
            return 1;
        }
    }
    const vector<Seg> &A=t[0].seg, &B=t[1].seg;

    // closest approach. Lines that don't intersect are closest at an end of one of them
    double best=1e18, sa=0, sb=0;
    XY pa{0,0}, pb{0,0};
    vector<double> crossings; // distance along A
    for (auto& g : A) {
        for (auto& k : B) {
            if (boxGap(g, k) > best) continue;
            double f, h;
            if (intersect(g, k, f, h)) {
                double s= g.s+f*dist(g.a,g.b);
                crossings.push_back(s);
                if (best > 0) { best=0; pa=pb=at(g,f); sa=s; sb=k.s+h*dist(k.a,k.b); }
                continue;
            }
            for (int e = 0; e < 4; ++e) {
                double fg, fk;
                if (e < 2) { fg=e; fk=nearest(e ? g.b : g.a, k); }
                else { fk=e-2; fg=nearest(e==3 ? k.b : k.a, g); }
                XY u=at(g,fg), v=at(k,fk);
                double d=dist(u,v);
                if (d < best) { best=d; pa=u; pb=v; sa=g.s+fg*dist(g.a,g.b); sb=k.s+fk*dist(k.a,k.b); }
            }
        }
    }
    double la1, lo1, la2, lo2;
    fl.from(pa, la1, lo1);
    fl.from(pb, la2, lo2);
    double apart= haversine(la1, lo1, la2, lo2);
    if (apart > 5000) {
        // far apart, where the flat map is less exact: use the recorded points on the globe
        double s0=0;
        apart=1e18;
        const vector<Pt> &R=t[0].raw, &Q=t[1].raw;
        for (size_t i = 0; i < R.size(); ++i) {
            if (i && !R[i].brk) s0 += haversine(R[i-1].la, R[i-1].lo, R[i].la, R[i].lo);
            double s1=0;
            for (size_t j = 0; j < Q.size(); ++j) {
                if (j && !Q[j].brk) s1 += haversine(Q[j-1].la, Q[j-1].lo, Q[j].la, Q[j].lo);
                double d= haversine(R[i].la, R[i].lo, Q[j].la, Q[j].lo);
                if (d < apart) { apart=d; la1=R[i].la; lo1=R[i].lo; la2=Q[j].la; lo2=Q[j].lo; sa=s0; sb=s1; }
            }
        }
    }

    // meetings: walk along A and note where B is within the tolerance.
    // Stretches of A less than 4 tolerances apart are joined together.
    vector<Meet> meets;
    if (best <= tol) {
        double step=tol/4;
        for (auto& g : A) {
            double l=dist(g.a,g.b);
            int n= max(1, int(ceil(l/step)));
            for (int i = 0; i <= n; ++i) {
                double s=g.s+l*i/n;
                Seg pt={at(g,double(i)/n), at(g,double(i)/n), s};
                double d=1e18, bs=0;
                for (auto& k : B) {
                    if (boxGap(pt, k) > min(tol, d)) continue;
                    double f=nearest(pt.a, k), e=dist(pt.a, at(k,f));
                    if (e < d) { d=e; bs=k.s+f*dist(k.a,k.b); }
                }
                if (d > tol) continue;
                if (meets.empty() || s-meets.back().to > 4*tol)
                    meets.push_back({s, s, d, s, bs, pt.a, false});
                Meet& m=meets.back();
                m.to=s;
                if (d < m.best) { m.best=d; m.sa=s; m.sb=bs; m.p=pt.a; }
            }
        }
        for (double s : crossings)
            for (auto& m : meets)
                if (s >= m.from-step && s <= m.to+step) m.cross=true;
    }
    double shared=0;
    int ncross=0, nshared=0, nclose=0;
    // passing straight over a line at an angle is within tolerance for a short way only
    auto isShared= [&](const Meet& m) { return m.to-m.from > 6*tol; };
    for (auto& m : meets) {
        if (isShared(m)) { nshared++; shared += m.to-m.from; }
        else if (m.cross) ncross++;
        else nclose++;
    }

    if (plot) {
        for (int i = 0; i < 2; ++i)
            for (auto& p : t[i].raw)
                printf("%c %.7f %.7f %d\n", "AB"[i], p.la, p.lo, p.brk);
        for (auto& m : meets) {
            double y, x;
            fl.from(m.p, y, x);
            printf("%c %.7f %.7f 0\n", isShared(m) ? 'S' : m.cross ? 'X' : 'N', y, x);
        }
        printf("C %.7f %.7f 0\nC %.7f %.7f 0\n", la1, lo1, la2, lo2);
        return 0;
    }

    printf("A: %s\nB: %s\n", fn[0], fn[1]);
    if (!crossings.empty()) printf("cross:    yes\n");
    else if (best <= tol) printf("cross:    no, but they come within %.0f m\n", tol);
    else printf("cross:    no\n");
    if (apart >= 1000) printf("closest:  %.2f km apart\n", apart/1000);
    else printf("closest:  %.1f m apart%s\n", apart, crossings.empty() ? "" : " (first crossing)");
    printf("          A at %.2f km (%.6f, %.6f)\n", sa/1000, la1, lo1);
    printf("          B at %.2f km (%.6f, %.6f)\n", sb/1000, la2, lo2);
    if (!meets.empty()) {
        printf("meetings: %d shared stretches (%.2f km of A), %d simple crossings, %d close passes\n",
               nshared, shared/1000, ncross, nclose);
        printf("%10s %10s %10s  %-9s %s\n", "A from km", "A to km", "B near km", "kind", "closest place");
        for (auto& m : meets) {
            double y, x;
            fl.from(m.p, y, x);
            printf("%10.2f %10.2f %10.2f  %-9s %.6f, %.6f\n", m.from/1000, m.to/1000, m.sb/1000,
                   isShared(m) ? "shared" : m.cross ? "crossing" : "close", y, x);
        }
    }
    return 0;
}
