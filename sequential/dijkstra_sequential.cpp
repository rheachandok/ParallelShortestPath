#include <iostream>
#include <vector>
#include <queue>
#include <limits>
#include "../algorithm_fns.h"

using namespace std;

vector<int> dijkstra(int nodes, vector<vector<pair<int, int>>> &graph, int source, vector<int> &pred) {
    vector<int> dist(nodes, numeric_limits<int>::max());
    pred.assign(nodes, -1);
    dist[source] = 0;

    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq;
    pq.push({0, source});

    while (!pq.empty()) {
        int u = pq.top().second;
        int current_dist = pq.top().first;
        pq.pop();

        if (current_dist > dist[u])
            continue;

        for (auto edge : graph[u]) {
            int v = edge.first;
            int weight = edge.second;
            if (dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                pred[v] = u;
                pq.push({dist[v], v});
            }
        }
    }

    return dist;
}
