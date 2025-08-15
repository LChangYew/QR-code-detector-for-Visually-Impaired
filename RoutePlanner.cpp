#include "RoutePlanner.h"
#include <queue>
#include <fstream>
#include <sstream>
#include <cmath>
#include <random>
#include <stdexcept>
#include <opencv2/opencv.hpp>

using namespace std;

bool RoutePlanner::loadMap(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Failed to open file: " << filename << endl;
        return false;
    }



    string line;
    graph.clear();
    int lineNumber = 0;
    while (getline(file, line)) {
        lineNumber++;
        istringstream iss(line);
        string token, nodeId;
        float x = 0.0f, y = 0.0f;

        if (!getline(iss, nodeId, ',') || nodeId.empty()) {
            cerr << "Line " << lineNumber << ": Missing or invalid node ID" << endl;
            continue;
        }
        if (!getline(iss, token, ',')) {
            cerr << "Line " << lineNumber << ": Missing X coordinate" << endl;
            continue;
        }
        try { x = stof(token); }
        catch (...) { cerr << "Line " << lineNumber << ": Invalid X coordinate" << endl; continue; }
        if (!getline(iss, token, ',')) {
            cerr << "Line " << lineNumber << ": Missing Y coordinate" << endl;
            continue;
        }
        try { y = stof(token); }
        catch (...) { cerr << "Line " << lineNumber << ": Invalid Y coordinate" << endl; continue; }

        GraphNode node;
        node.id = nodeId;
        node.coords = Point2f(x, y); // Relative coordinates (0-1)

        string neighborId;
        int cost = 0;
        while (getline(iss, token, ',')) {
            if (token.empty()) break;
            neighborId = token;
            if (!getline(iss, token, ',')) {
                cerr << "Line " << lineNumber << ": Missing cost for neighbor " << neighborId << endl;
                break;
            }
            try { cost = stoi(token); }
            catch (...) { cerr << "Line " << lineNumber << ": Invalid cost for neighbor " << neighborId << endl; continue; }
            node.neighbors.push_back({ neighborId, cost });
        }
        graph[nodeId] = node;
    }
    file.close();
    cout << "Total nodes loaded: " << graph.size() << endl;
    return !graph.empty();
}

int RoutePlanner::heuristic(const string& a, const string& b) {
    if (graph.find(a) == graph.end() || graph.find(b) == graph.end()) return 0;
    Point2f posA = graph[a].coords;
    Point2f posB = graph[b].coords;
    return static_cast<int>(sqrt(pow(posA.x - posB.x, 2) + pow(posA.y - posB.y, 2)));
}

vector<string> RoutePlanner::findPath(const string& start, const string& goal) {
    map<string, string> cameFrom;
    map<string, int> costSoFar;
    priority_queue<pair<int, string>, vector<pair<int, string>>, greater<>> frontier;

    frontier.push({ 0, start });
    costSoFar[start] = 0;

    while (!frontier.empty()) {
        string current = frontier.top().second;
        frontier.pop();

        if (current == goal) break;

        for (const auto& neighbor : graph[current].neighbors) {
            int newCost = costSoFar[current] + neighbor.second;
            if (!costSoFar.count(neighbor.first) || newCost < costSoFar[neighbor.first]) {
                costSoFar[neighbor.first] = newCost;
                int priority = newCost + heuristic(neighbor.first, goal);
                frontier.push({ priority, neighbor.first });
                cameFrom[neighbor.first] = current;
            }
        }
    }

    vector<string> path;
    if (!cameFrom.count(goal)) return path;
    string current = goal;
    while (current != start) {
        path.push_back(current);
        current = cameFrom[current];
    }
    path.push_back(start);
    reverse(path.begin(), path.end());
    return path;
}

// Calculate turn angle from current node to next node
string RoutePlanner::getTurnInstruction(const string& start, const string& next) {
    if (graph.find(start) == graph.end() || graph.find(next) == graph.end()) {
        return "No direction available.";
    }

    Point2f s = graph[start].coords;
    Point2f n = graph[next].coords;

    float dx = n.x - s.x;
    float dy = n.y - s.y;
    float angle = atan2(dy, dx) * 180.0 / CV_PI; // Convert to degrees
    if (angle < 0) angle += 360; // Normalize

    return "Turn " + to_string(static_cast<int>(angle)) + " degrees.";
}


vector<string> RoutePlanner::getNodeIds() const {
    vector<string> nodeIds;
    for (const auto& pair : graph) {
        nodeIds.push_back(pair.first);
    }
    return nodeIds;
}

void RoutePlanner::displayRoute(const vector<string>& path) {
    // Load the map image
    Mat mapImage = imread("floor_plan.jpg", IMREAD_COLOR);
    if (mapImage.empty()) {
        cerr << "Error: Could not load map image 'floor_plan.jpg'" << endl;
        return;
    }

    // Get actual image dimensions
    int imgWidth = mapImage.cols; // 1646
    int imgHeight = mapImage.rows; // 478
    cout << "Image dimensions: " << imgWidth << "x" << imgHeight << endl;

    // Resize to 90% to fit display (optional, adjust scale as needed)
    double scale = 0.9;
    int displayWidth = static_cast<int>(imgWidth * scale);
    int displayHeight = static_cast<int>(imgHeight * scale);
    cv::resize(mapImage, mapImage, cv::Size(displayWidth, displayHeight));

    const int nodeRadius = 10;
    const Scalar nodeColor(0, 0, 255); // Red nodes
    const Scalar edgeColor(0, 0, 0);   // Black edges
    const Scalar pathColor(255, 0, 0); // Blue path

    cout << "Displaying route. Graph size: " << graph.size() << ", Path size: " << path.size() << endl;
    if (graph.empty()) {
        cout << "No nodes to display! Check FloorMap.csv loading." << endl;
        return;
    }

    // Draw all edges first (below path)
    bool edgesDrawn = false;
    for (const auto& pair : graph) {
        const GraphNode& node = pair.second;
        for (const auto& neighbor : node.neighbors) {
            if (graph.find(neighbor.first) != graph.end()) {
                const GraphNode& neighborNode = graph[neighbor.first];
                float startX = node.coords.x * displayWidth;
                float startY = (1.0 - node.coords.y) * displayHeight;
                float endX = neighborNode.coords.x * displayWidth;
                float endY = (1.0 - neighborNode.coords.y) * displayHeight;
                int x1 = static_cast<int>(startX + 0.5);
                int y1 = static_cast<int>(startY + 0.5);
                int x2 = static_cast<int>(endX + 0.5);
                int y2 = static_cast<int>(endY + 0.5);
                Point2f startCoords(x1, y1);
                Point2f endCoords(x2, y2);

                if (x1 >= -5 && x1 <= displayWidth + 5 && y1 >= -5 && y1 <= displayHeight + 5 &&
                    x2 >= -5 && x2 <= displayWidth + 5 && y2 >= -5 && y2 <= displayHeight + 5) {
                    try {
                        line(mapImage, startCoords, endCoords, edgeColor, 3); // Thicker black edges (3 pixels)
                        edgesDrawn = true;
                    }
                    catch (const exception& e) {
                        cerr << "Error drawing edge from " << node.id << " to " << neighbor.first << ": " << e.what() << endl;
                    }
                }
                else {
                    cerr << "Skipping edge from " << node.id << " to " << neighbor.first << " due to out-of-bounds coordinates" << endl;
                }
            }
        }
    }
    if (!edgesDrawn) cout << "No edges drawn!" << endl;

    // Draw path on top of edges
    if (!path.empty()) {
        bool pathDrawn = false;
        for (size_t i = 1; i < path.size(); ++i) {
            if (graph.find(path[i - 1]) != graph.end() && graph.find(path[i]) != graph.end()) {
                const GraphNode& startNode = graph[path[i - 1]];
                const GraphNode& endNode = graph[path[i]];
                float startX = startNode.coords.x * displayWidth;
                float startY = (1.0 - startNode.coords.y) * displayHeight;
                float endX = endNode.coords.x * displayWidth;
                float endY = (1.0 - endNode.coords.y) * displayHeight;
                int x1 = static_cast<int>(startX + 0.5);
                int y1 = static_cast<int>(startY + 0.5);
                int x2 = static_cast<int>(endX + 0.5);
                int y2 = static_cast<int>(endY + 0.5);
                Point2f startCoords(x1, y1);
                Point2f endCoords(x2, y2);

                if (x1 >= -5 && x1 <= displayWidth + 5 && y1 >= -5 && y1 <= displayHeight + 5 &&
                    x2 >= -5 && x2 <= displayWidth + 5 && y2 >= -5 && y2 <= displayHeight + 5) {
                    try {
                        line(mapImage, startCoords, endCoords, pathColor, 6); // Thicker blue path (6 pixels)
                        pathDrawn = true;
                    }
                    catch (const exception& e) {
                        cerr << "Error drawing path segment from " << path[i - 1] << " to " << path[i] << ": " << e.what() << endl;
                    }
                }
                else {
                    cerr << "Skipping path segment from " << path[i - 1] << " to " << path[i] << " due to out-of-bounds coordinates" << endl;
                }
            }
        }
        if (!pathDrawn) cout << "No path drawn!" << endl;
    }
    else {
        cout << "No path to draw (self-loop or invalid path)." << endl;
    }

    // Draw all nodes on top
    bool nodesDrawn = false;
    for (const auto& pair : graph) {
        const GraphNode& node = pair.second;
        float scaledX = node.coords.x * displayWidth;
        float scaledY = (1.0 - node.coords.y) * displayHeight;
        int x = static_cast<int>(scaledX + 0.5);
        int y = static_cast<int>(scaledY + 0.5);
        Point2f scaledCoords(x, y);
        cout << "Node " << node.id << " at relative (" << node.coords.x << "," << node.coords.y << ") scaled to (" << x << "," << y << ")" << endl;

        if (x >= 0 && x <= displayWidth && y >= 0 && y <= displayHeight) {
            try {
                circle(mapImage, scaledCoords, nodeRadius, nodeColor, -1);
                putText(mapImage, node.id, Point(x + 15, y - 15), FONT_HERSHEY_SIMPLEX, 0.5, nodeColor, 1);
                nodesDrawn = true;
            }
            catch (const exception& e) {
                cerr << "Error drawing node " << node.id << " at (" << x << "," << y << "): " << e.what() << endl;
            }
        }
        else {
            cerr << "Skipping node " << node.id << " due to out-of-bounds coordinates (" << x << "," << y << ")" << endl;
        }
    }
    if (!nodesDrawn) cout << "No nodes drawn!" << endl;

    // Display the map with route (always show window)
    try {
        namedWindow("Route Guidance", WINDOW_NORMAL); // Use WINDOW_NORMAL for manual sizing
        resizeWindow("Route Guidance", displayWidth, displayHeight); // Set window size
        imshow("Route Guidance", mapImage);
        cout << "Image shown. Press any key to close this window..." << endl;
        waitKey(0); // Wait for key press before proceeding
    }
    catch (const exception& e) {
        cerr << "Error displaying window: " << e.what() << endl;
    }
    // destroyAllWindows() is called by the next iteration or program exit
}