#include <iostream>
#include <vector>
#include <queue>
#include <limits>
#include <omp.h>
#include <atomic>
#include "../algorithm_fns.h"

using namespace std;

#define INF numeric_limits<int>::max()

// Parallel forward/backward Dijkstra. The forward sweep is run to completion so
// the returned distance vector is the full single-source result from `source`,
// matching the sequential reference. Each forward expansion relaxes the popped
// node's out-edges in parallel.
vector<int> parallelBidirectionalDijkstra(int nodes, vector<vector<pair<int, int>>> &graph,
                                          int source, int target, int num_threads, vector<int> &pred) {
    vector<int> distF(nodes, INF), distB(nodes, INF);
    vector<bool> visitedF(nodes, false), visitedB(nodes, false);
    pred.assign(nodes, -1);

    distF[source] = 0;
    distB[target] = 0;

    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pqF, pqB;
    pqF.push({0, source});
    pqB.push({0, target});

    // Reverse graph for backward search
    vector<vector<pair<int, int>>> reverseGraph(nodes);
    for (int u = 0; u < nodes; ++u) {
        for (auto &[v, w] : graph[u]) {
            reverseGraph[v].push_back({u, w});
        }
    }

    omp_set_num_threads(num_threads);

    while (!pqF.empty() || !pqB.empty()) {
        // Forward expansion
        if (!pqF.empty()) {
            auto [d, u] = pqF.top(); pqF.pop();
            if (!visitedF[u] && d <= distF[u]) {
                visitedF[u] = true;

                int deg = (int)graph[u].size();
                #pragma omp parallel for
                for (int idx = 0; idx < deg; ++idx) {
                    int v = graph[u][idx].first;
                    int w = graph[u][idx].second;
                    if (distF[u] + w < distF[v]) {
                        #pragma omp critical
                        {
                            if (distF[u] + w < distF[v]) {
                                distF[v] = distF[u] + w;
                                pred[v] = u;
                                pqF.push({distF[v], v});
                            }
                        }
                    }
                }
            }
        }

        // Backward expansion
        if (!pqB.empty()) {
            auto [d, u] = pqB.top(); pqB.pop();
            if (!visitedB[u] && d <= distB[u]) {
                visitedB[u] = true;

                int deg = (int)reverseGraph[u].size();
                #pragma omp parallel for
                for (int idx = 0; idx < deg; ++idx) {
                    int v = reverseGraph[u][idx].first;
                    int w = reverseGraph[u][idx].second;
                    if (distB[u] + w < distB[v]) {
                        #pragma omp critical
                        {
                            if (distB[u] + w < distB[v]) {
                                distB[v] = distB[u] + w;
                                pqB.push({distB[v], v});
                            }
                        }
                    }
                }
            }
        }
    }

    return distF;
}
