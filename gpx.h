// Shared by gpchar and gpcmp: read a gpx track, work in metres.
#ifndef GPX_H
#define GPX_H
#include<cmath>
#include<cstdio>
#include<cstdlib>
#include<cstring>
#include<algorithm>
#include<iostream>
#include<string>
#include<vector>
#include<libxml/parser.h>
#include<libxml/tree.h>

struct Pt {
    double la, lo;
    bool brk; // true if this point starts a new trkseg, i.e. it's not joined to the previous one
};
struct XY { double x, y; };

inline std::vector<Pt> readTrack(const char* filename)
{
    std::vector<Pt> v;
    xmlDoc* doc = xmlReadFile(filename, NULL, 0);
    if (!doc) {
        std::cerr << "Error: unable to parse file " << filename << std::endl;
        exit(EXIT_FAILURE);
    }
    xmlNode* root = xmlDocGetRootElement(doc);
    auto is = [](xmlNode* n, const char* s) { return n->type==XML_ELEMENT_NODE && !strcmp((const char*)n->name, s); };
    for (xmlNode* t = root ? root->children : NULL; t; t = t->next) {
        if (!is(t, "trk")) continue;
        for (xmlNode* s = t->children; s; s = s->next) {
            if (!is(s, "trkseg")) continue;
            bool brk=true;
            for (xmlNode* p = s->children; p; p = p->next) {
                if (!is(p, "trkpt")) continue;
                xmlChar* la = xmlGetProp(p, BAD_CAST "lat");
                xmlChar* lo = xmlGetProp(p, BAD_CAST "lon");
                if (la && lo) {
                    v.push_back({atof((char*)la), atof((char*)lo), brk});
                    brk=false;
                }
                xmlFree(la);
                xmlFree(lo);
            }
        }
    }
    xmlFreeDoc(doc);
    return v;
}

// great-circle distance in metres
inline double haversine(double la1, double lo1, double la2, double lo2)
{
    const double R=6371000., rad=M_PI/180.;
    double a=sin((la2-la1)*rad/2), o=sin((lo2-lo1)*rad/2);
    return 2*R*asin(sqrt(std::min(1., a*a + cos(la1*rad)*cos(la2*rad)*o*o)));
}

// Flat map in metres around a reference point. Good for tracks up to a few hundred km.
struct Flat {
    double la0, lo0, kx, ky;
    Flat(double la, double lo) : la0(la), lo0(lo) {
        ky= 6371000.*M_PI/180.;
        kx= ky*cos(la*M_PI/180.);
    }
    XY to(double la, double lo) const { return {(lo-lo0)*kx, (la-la0)*ky}; }
    void from(XY p, double& la, double& lo) const { la= la0+p.y/ky; lo= lo0+p.x/kx; }
};

inline double dist(XY a, XY b) { return hypot(a.x-b.x, a.y-b.y); }

// tolerance argument, in metres
inline double readTol(const char* s)
{
    char* end;
    double t= strtod(s, &end);
    if (*end || !(t >= 1 && t <= 1000)) {
        std::cerr << "Error: tolerance must be between 1 and 1000 metres" << std::endl;
        exit(EXIT_FAILURE);
    }
    return t;
}
#endif
