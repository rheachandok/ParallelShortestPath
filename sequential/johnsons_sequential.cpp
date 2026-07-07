#include <iostream>
#include <vector>
#include <tuple>
#include <limits>
#include "../algorithm_fns.h"

using namespace std;

#define INF numeric_limits<int>::max()

vector<vector<int>> johnsons(int nodes, const vector<tuple<int, int, int>> &edges, vector<vector<int>> &pred) {
    // Add virtual node and initialize Bellman-Ford
    int bellmanNodes = nodes + 1;
    vector<int> h(bellmanNodes, INF);
    h[nodes] = 0;

    vector<tuple<int, int, int>> bellmanEdges = edges;
    for (int i = 0; i < nodes; i++) {
        bellmanEdges.emplace_back(nodes, i, 0);
    }

    // Bellman-Ford with virtual node
    for (int i = 0; i < bellmanNodes - 1; i++) {
        for (const auto &[u, v, weight] : bellmanEdges) {
            if (h[u] != INF && h[u] + weight < h[v]) {
                h[v] = h[u] + weight;
            }
	}
    }

    // Negative cycle detection
    for (const auto &[u, v, weight] : bellmanEdges) {
        if (h[u] != INF && h[u] + weight < h[v]) {
            cerr << "Graph contains negative weight cycle!" << endl;
            pred.assign(nodes, vector<int>(nodes, -1));
            return {};
        }
    }

    // Remove virtual node's potential
    h.pop_back();

    // Build reweighted adjacency list.
    vector<vector<pair<int, int>>> adj(nodes);
    for (const auto &[u, v, weight] : edges) {
        if (h[u] != INF && h[v] != INF) {
            adj[u].emplace_back(v, weight + h[u] - h[v]);
        }
    }

    vector<vector<int>> dist(nodes, vector<int>(nodes, INF));
    pred.assign(nodes, vector<int>(nodes, -1));

    // Run Dijkstra for each node
    for (int src = 0; src < nodes; src++) {
        vector<int> minDist(nodes, INF);
        minDist[src] = 0;

        vector<bool> visited(nodes, false);
        for (int i = 0; i < nodes; i++) {
            int u = -1;
            for (int j = 0; j < nodes; j++) {
                if (!visited[j] && (u == -1 || minDist[j] < minDist[u])) {
                    u = j;
                }
            }

            if (u == -1 || minDist[u] == INF) break;
            visited[u] = true;

            for (const auto &[v, w] : adj[u]) {
                if (minDist[u] + w < minDist[v]) {
                    minDist[v] = minDist[u] + w;
                    pred[src][v] = u;
                }
            }
        }

        for (int i = 0; i < nodes; i++) {
            dist[src][i] = (minDist[i] == INF) ? INF : minDist[i] - h[src] + h[i];
        }
    }

    return dist;
}
