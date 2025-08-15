#ifndef ROUTE_PLANNER_H
#define ROUTE_PLANNER_H

#include <string>
#include <map>
#include <vector>
#include <opencv2/core.hpp> // <-- Required for Point2f

using namespace std;
using namespace cv;

struct GraphNode {
    string id;
    vector<pair<string, int>> neighbors;
    Point2f coords; // <-- ? ADD THIS LINE
};

class RoutePlanner {
public:
    bool loadMap(const string& filename);
    vector<string> findPath(const string& start, const string& goal);
    vector<string> getNodeIds() const;
    void displayRoute(const vector<string>& path);
    // RoutePlanner.h
    string getTurnInstruction(const string& start, const string& next);


private:
    map<string, GraphNode> graph;
    int heuristic(const string& a, const string& b);
};

#endif
