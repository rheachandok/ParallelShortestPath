#include <iostream>
#include <vector>
#include <queue>
#include <limits>
#include <unordered_set>
#include "../algorithm_fns.h"

using namespace std;

#define INF numeric_limits<int>::max()

// Computes single-source shortest distances from `source` using a forward
// Dijkstra sweep (the forward half of the bidirectional search). Returns the
// distance vector and fills pred with the shortest-path tree predecessors.
vector<int> bidirectionalDijkstra(int nodes, vector<vector<pair<int, int>>> &graph, int source, int target, vector<int> &pred) {
    vector<int> distF(nodes, INF);
    pred.assign(nodes, -1);
    distF[source] = 0;

    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pqF;
    pqF.push({0, source});

    while (!pqF.empty()) {
        auto [d, u] = pqF.top(); pqF.pop();
        if (d > distF[u]) continue;

        for (auto &[v, w] : graph[u]) {
            if (distF[u] + w < distF[v]) {
                distF[v] = distF[u] + w;
                pred[v] = u;
                pqF.push({distF[v], v});
            }
        }
    }

    return distF;
}
