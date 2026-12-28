// gpchar: what sort of route is a gpx track? Laps, down-and-back, loop or one-way?
//
// The track is resampled to evenly spaced points. For each point we look for other
// parts of the route which pass within the tolerance, and check the direction of travel:
//   same direction     -> that stretch was covered again, as in laps
//   opposite direction -> that stretch was retraced, as in down-and-back
#include "gpx.h"
using namespace std;

const double SAMEDIR=0.7; // cosine of about 45 degrees

double median(vector<double> v)
{
    if (v.empty()) return 0;
    nth_element(v.begin(), v.begin()+v.size()/2, v.end());
    return v[v.size()/2];
}

string len(double m)
{
    char b[40];
    if (m >= 1000) snprintf(b, sizeof b, "%.2f km", m/1000);
    else snprintf(b, sizeof b, "%.0f m", m);
    return b;
}

void characterise(const char* fn, double tol)
{
    vector<Pt> raw= readTrack(fn);
    printf("%s\n", fn);
    if (raw.size() < 2) {
        printf("  verdict:    no usable track (%zu points)\n", raw.size());
        return;
    }
    Flat fl(raw[0].la, raw[0].lo);
    double total=0;
    for (size_t i = 1; i < raw.size(); ++i)
        total += haversine(raw[i-1].la, raw[i-1].lo, raw[i].la, raw[i].lo);
    double gap= haversine(raw[0].la, raw[0].lo, raw.back().la, raw.back().lo);
    printf("  length:     %s (%zu points)\n", len(total).c_str(), raw.size());
    printf("  start-end:  %s apart\n", len(gap).c_str());

    // drop points which hardly move: gps jitter while standing still looks like retracing
    vector<XY> p;
    for (auto& r : raw) {
        XY q= fl.to(r.la, r.lo);
        if (p.empty() || dist(p.back(), q) >= 5)
            p.push_back(q);
    }
    vector<double> cum(p.size(), 0.);
    for (size_t i = 1; i < p.size(); ++i)
        cum[i]= cum[i-1]+dist(p[i-1], p[i]);
    double L= cum.back();
    if (L < 4*tol) {
        printf("  verdict:    too short to tell\n");
        return;
    }

    // evenly spaced points
    double ds= max(tol/2.5, L/20000);
    int n= int(L/ds)+1;
    vector<XY> q(n), dir(n);
    for (size_t i = 0, s = 0; i < (size_t)n; ++i) {
        double d= i*ds;
        while (s+2 < p.size() && cum[s+1] < d) s++;
        double f= min(1., (d-cum[s])/(cum[s+1]-cum[s]));
        q[i]= {p[s].x+f*(p[s+1].x-p[s].x), p[s].y+f*(p[s+1].y-p[s].y)};
    }
    for (int i = 0; i < n; ++i) {
        XY a=q[max(0,i-2)], b=q[min(n-1,i+2)];
        double l= dist(a,b);
        dir[i]= l>0 ? XY{(b.x-a.x)/l, (b.y-a.y)/l} : XY{0,0};
    }

    int nsame=0, nopp=0, nboth=0, first=-1, last=-1;
    int gsame= int(ceil(4*tol/ds));
    vector<double> lapgap, mid;
    for (int i = 0; i < n; ++i) {
        bool same=false, opp=false;
        int next=-1, near=-1;   // next pass in same direction, nearest in opposite direction
        double nextd=0, neard=0;
        // Look forwards then backwards along the route. It only counts as coming back if the route
        // went well away in between, otherwise gps drift during a long stop looks like tiny laps.
        for (int way = 1; way >= -1; way -= 2) {
          double far=0;
          for (int j = i+way; j >= 0 && j < n; j += way) {
            double dx=q[i].x-q[j].x, dy=q[i].y-q[j].y, d=sqrt(dx*dx+dy*dy);
            far= max(far, d);
            if (d > tol || far <= 2*tol) continue;
            double c= dir[i].x*dir[j].x + dir[i].y*dir[j].y;
            if (c > SAMEDIR) {
                same=true;
                // closest point of the next pass only, not of later passes
                if (j > i && (next < 0 || (j-next <= gsame && d < nextd))) { next=j; nextd=d; }
            } else if (c < -SAMEDIR) {
                opp=true;
                if (near < 0 || d < neard) { near=j; neard=d; }
            }
          }
        }
        if (same) { nsame++; if (first<0) first=i; last=i; }
        if (opp) { nopp++; mid.push_back((i+near)*ds/2); }
        if (same && opp) nboth++;
        if (next >= 0) lapgap.push_back((next-i)*ds);
    }
    double fsame= double(nsame)/n, fopp= double(nopp)/n, fboth= double(nboth)/n;
    double lap= median(lapgap);
    double laps= lap>0 ? (last-first+1)*ds/lap : 0;
    double turn= median(mid);
    bool closed= gap <= min(500., 0.05*total); // finishes near enough to the start

    printf("  repeated:   %.0f%% of route covered again in the same direction\n", 100*fsame);
    printf("  retraced:   %.0f%% of route covered in both directions\n", 100*fopp);

    string v;
    char b[200];
    if (fboth >= 0.5) {
        snprintf(b, sizeof b, "repeated down-and-back, about %.1f round trips of %s", laps, len(lap).c_str());
        v=b;
    } else if (fsame >= 0.3) {
        snprintf(b, sizeof b, "laps, about %.1f of %s", laps, len(lap).c_str());
        v=b;
        if (fopp >= 0.15) v += ", with some stretches retraced";
    } else if (fopp >= 0.7) {
        v= "down-and-back, turning at about " + len(turn);
        if (!closed) v += ", not finishing at the start";
    } else if (fopp >= 0.15) {
        v= closed ? "loop, partly down-and-back" : "one-way, partly retraced";
    } else
        v= closed ? "single loop" : "one-way";
    printf("  verdict:    %s\n", v.c_str());
}

int main(int argc, char** argv)
{
    double tol=25;
    int a=1;
    if (argc > 2 && !strcmp(argv[1], "-t")) { tol= readTol(argv[2]); a=3; }
    if (a >= argc) {
        cerr << "Usage: " << argv[0] << " [-t tolerance in metres, default 25] <gpx file> ..." << endl;
        return 1;
    }
    for (; a < argc; ++a)
        characterise(argv[a], tol);
    return 0;
}
