#include <iostream>
#include <vector>
#include <limits>
#include "../algorithm_fns.h"

using namespace std;

#define INF numeric_limits<int>::max()

// Floyd-Warshall function (Sequential)
vector<vector<int>> floydWarshall(vector<vector<int>> &dist, vector<vector<int>> &pred) {

    int V = dist.size();

    // pred[i][j] = predecessor of j on the shortest path from i.
    pred.assign(V, vector<int>(V, -1));
    for (int i = 0; i < V; i++) {
        for (int j = 0; j < V; j++) {
            if (i != j && dist[i][j] != INF) {
                pred[i][j] = i;
            }
        }
    }

    for (int k = 0; k < V; k++) {  // Intermediate node
        for (int i = 0; i < V; i++) {  // Source node
            if (dist[i][k] == INF) continue;
            for (int j = 0; j < V; j++) {  // Destination node
                if (dist[k][j] == INF) continue;
                int alt = dist[i][k] + dist[k][j];
                if (alt < dist[i][j]) {
                    dist[i][j] = alt;
                    pred[i][j] = pred[k][j];
                }
            }
        }
    }

    return dist;
}
