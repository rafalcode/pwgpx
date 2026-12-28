// gp3: like gp1/gp2, but distances are in metres (haversine), and the track is
// first resampled to N points equally spaced along the route, so that big tracks
// (10k+ points) give a matrix of manageable size.
// Output: "# key value" header lines, then one row per point:
// distance along route (m), followed by its distance (m) to every point.
#include<iostream>
#include<cstdio>
#include<cstdlib>
#include<vector>
#include<libxml/parser.h>
#include<libxml/tree.h>
#include<cmath>
#include<string>

using namespace std;

// Class to hold track point data
class TrackPoint {
    public:
        double la;
        double lo;
        double el;

        TrackPoint(double lat, double lon, double ele) 
            : la(lat), lo(lon), el(ele) {}
        // note: latitude(lat) means that the latitude member variable is initialized with the value of lat, usw.

        void print() const {
            cout << "La: " << la << ", Lo: " << lo << ", El: " << el << endl;
        }
};

struct ptsandLabel {
    string lab;
    vector<TrackPoint> tpvec; // trackpoint vector
};

// std::vector<TrackPoint> parseGpx(const char* filename)
ptsandLabel parseGpx(const char* filename)
{
    std::vector<TrackPoint> trackPoints;

    xmlDoc* doc = xmlReadFile(filename, NULL, 0);
    if (doc == NULL) {
        std::cerr << "Error: unable to parse file " << filename << std::endl;
        exit(EXIT_FAILURE);
    }

    xmlNode* root = xmlDocGetRootElement(doc);
    // need a beginning(start) label lat_long style
    bool first=0;
    char buf[100]={0};
    string begLab;

    for (xmlNode* node = root->children; node; node = node->next) {
        if (xmlStrcmp(node->name, BAD_CAST "trk") == 0) {
            for (xmlNode* trkseg = node->children; trkseg; trkseg = trkseg->next) {
                if (xmlStrcmp(trkseg->name, BAD_CAST "trkseg") == 0) {
                    for (xmlNode* trkpt = trkseg->children; trkpt; trkpt = trkpt->next) {
                        if (xmlStrcmp(trkpt->name, BAD_CAST "trkpt") == 0) {
                            // Get latitude and longitude attributes
                            xmlChar* latStr = xmlGetProp(trkpt, BAD_CAST "lat");
                            xmlChar* lonStr = xmlGetProp(trkpt, BAD_CAST "lon");
                            // xmlChar is a standard char*, so you can:
                            // printf("lastr: %s\n", latStr); 
                            if(!first) {
                                // begLab = string(latStr) + "_" + string(lonStr);
                                // // that's not working.
                                snprintf(buf, 100, "begpt_%s_%s", latStr, lonStr);
                                begLab = string(buf);
                                // begLab = "place0";
                                first=1;
                            }
                            // printf("lastr: %s\n", latStr); 

                            double latitude = latStr ? atof((char*)latStr) : 0.0;
                            double longitude = lonStr ? atof((char*)lonStr) : 0.0;

                            // Get elevation child node
                            double elevation = 0.0;
                            xmlNode* eleNode = trkpt->children;
                            while (eleNode && xmlStrcmp(eleNode->name, BAD_CAST "ele") != 0) {
                                eleNode = eleNode->next;
                            }
                            if (eleNode) {
                                xmlChar* eleStr = xmlNodeGetContent(eleNode);
                                elevation = eleStr ? atof((char*)eleStr) : 0.0;
                                xmlFree(eleStr);
                            }

                            // Create TrackPoint and add to vector
                            trackPoints.emplace_back(latitude, longitude, elevation);

                            xmlFree(latStr);
                            xmlFree(lonStr);
                        }
                    }
                }
            }
        }
    }
    xmlFreeDoc(doc);
    xmlCleanupParser();

    return {begLab, trackPoints};
}

// great-circle distance in metres
double haversine(const TrackPoint& a, const TrackPoint& b)
{
    const double R=6371000., rad=M_PI/180.;
    double sla=sin((b.la-a.la)*rad/2), slo=sin((b.lo-a.lo)*rad/2);
    double h= sla*sla + cos(a.la*rad)*cos(b.la*rad)*slo*slo;
    return 2*R*asin(sqrt(min(1., h)));
}

// n points equally spaced along the route, interpolating between recorded points.
// cum[i] is the distance along the route of tp[i].
vector<TrackPoint> resample(const vector<TrackPoint>& tp, const vector<double>& cum, int n)
{
    vector<TrackPoint> out;
    size_t s=0; // current segment, from tp[s] to tp[s+1]
    for (int i = 0; i < n; ++i) {
        double d= cum.back()*i/(n-1);
        while(s+2 < tp.size() && cum[s+1] < d)
            s++;
        double len= cum[s+1]-cum[s];
        double f= len>0 ? min(1., (d-cum[s])/len) : 0.;
        out.emplace_back(tp[s].la + f*(tp[s+1].la-tp[s].la),
                         tp[s].lo + f*(tp[s+1].lo-tp[s].lo),
                         tp[s].el + f*(tp[s+1].el-tp[s].el));
    }
    return out;
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " <gpx file> [number of points, default 500]" << endl;
        return 1;
    }
    int n= argc>2 ? atoi(argv[2]) : 500;
    if (n < 2 || n > 5000) {
        cerr << "Error: number of points must be between 2 and 5000" << endl;
        return 1;
    }

    auto tps = parseGpx(argv[1]);
    if (tps.tpvec.size() < 2) {
        cerr << "Error: need at least 2 track points in " << argv[1] << endl;
        return 1;
    }

    // true distance along the route, using every recorded point
    vector<double> cum(tps.tpvec.size(), 0.);
    for (size_t i = 1; i < cum.size(); ++i)
        cum[i]= cum[i-1] + haversine(tps.tpvec[i-1], tps.tpvec[i]);
    if (cum.back() <= 0) {
        cerr << "Error: track never moves in " << argv[1] << endl;
        return 1;
    }

    auto pts= resample(tps.tpvec, cum, n);

    printf("# label %s\n", tps.lab.c_str());
    printf("# recorded_points %zu\n", tps.tpvec.size());
    printf("# total_m %.1f\n", cum.back());
    for (int i = 0; i < n; ++i) {
        printf("%.1f", cum.back()*i/(n-1));
        for (int j = 0; j < n; ++j)
            printf(" %.1f", haversine(pts[i], pts[j]));
        printf("\n");
    }
    return 0;
}
