#include <iostream>
#include <vector>
#include <limits>
#include <fstream>
#include "../algorithm_fns.h"

using namespace std;

// Bellman-Ford function
vector<int> bellmanFord(int nodes, vector<vector<pair<int, int>>> &graph, int source, vector<int> &pred) {
    vector<int> dist(nodes, numeric_limits<int>::max()); // Distance array, initialized to INF
    pred.assign(nodes, -1);
    dist[source] = 0; // Distance to source is 0

    // Relax all edges |V|-1 times
    for (int i = 0; i < nodes - 1; i++) {
        for (int u = 0; u < nodes; u++) {
            for (auto edge : graph[u]) {
                int v = edge.first;
                int weight = edge.second;
                if (dist[u] != numeric_limits<int>::max() && dist[u] + weight < dist[v]) {
                    dist[v] = dist[u] + weight;
                    pred[v] = u;
                }
            }
        }
    }

    // Check for negative weight cycles
    for (int u = 0; u < nodes; u++) {
        for (auto edge : graph[u]) {
            int v = edge.first;
            int weight = edge.second;
            if (dist[u] != numeric_limits<int>::max() && dist[u] + weight < dist[v]) {
                cerr << "Graph contains a negative weight cycle!\n";
                return dist;
            }
        }
    }

    return dist;
}
