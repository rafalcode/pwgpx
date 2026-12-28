// leave out the haversine.
// note how no freeing of arrays is necessary 
// you can try, but because they are not pointers
#include<iostream>
#include<iomanip>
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

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <gpx file>" << std::endl;
        return 1;
    }

    // std::vector<TrackPoint> tps = parseGpx(argv[1]);
    auto tps = parseGpx(argv[1]);

    // Output each track point
    // Uses the print method in the class.
    // printf("Points from gpx file:\n"); 
    // for (const TrackPoint& point : tps.tpvec) {
    //     point.print();
    // }

    size_t sz= tps.tpvec.size();
    size_t sz2=((sz-1)*sz)/2; // total number of pairwise (p-w-) comparisons.
    // cout << "Num points= " << sz << " / Num p-w-comparisons= " << sz2 << endl;
    
    vector<double> dvec(sz2); // distance vec

    // double sum=0.;
    size_t k=0;
    // printf("Pairwise distance print for %s\n", tps.lab); 
    // cout << "Pairwise distance print for " << tps.lab << ":" << endl;
    // cout << tps.lab << endl;
    int maxit=int(sz-1);
    double totdist=0;
    for (int i = 0; i < maxit; ++i) {
        for (int j = maxit; j > i; --j) {
            dvec[k] = sqrt( pow(tps.tpvec[j].la - tps.tpvec[i].la, 2) + pow(tps.tpvec[j].lo - tps.tpvec[i].lo, 2) );
            // cout << dvec[k] << setw(8) << setprecision(6) << " "; // always so complicated
            printf("%4.6f ", dvec[k]);
            if(j==i+1)
                // when we reach this value of j we have i and its next point, so that's true distance covered.
                totdist += dvec[k];
            k++;
        }
        printf("\n"); 
    }
    // cout << tps.lab << endl;
    // printf("totdist_%2.6f\n", totdist);
    // or:
    cout << tps.lab << "_totdist_" << totdist << endl;

    return 0;
}
