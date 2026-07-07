#include <iostream>
#include <vector>
#include <limits>
#include <fstream>
#include <cstdlib>
#include <omp.h>
#include "utils/graph_utils.h"
#include "algorithm_fns.h"
#include <iomanip>
#include <cmath>
#include <unordered_map>
using namespace std;

static const int INF_INT = numeric_limits<int>::max();

void checkEquality(vector<int>& a, vector<int>& b) {
    if (a.size() != b.size()) {
        cerr << "Vectors are of different sizes. Parallel and Sequential versions don't return the same result.\n";
        return;
    }
    for (size_t i = 0; i < a.size(); ++i) {
        if (a[i] != b[i]) {
            cerr << "Parallel and Sequential versions don't return the same result\n";
            cerr << "Mismatch at index:"<<i<<"\n";
            return;
        }
    }
    cerr << "Parallel and Sequential versions return the same result\n";
}

void check2dEquality(vector<vector<int>> &a, vector<vector<int>> &b)
{
    if (a.size() != b.size()) {
        cerr << "2D vectors are of different sizes. Parallel and Sequential versions don't return the same result.\n";
        return;
    }

    for (size_t i = 0; i < a.size(); ++i) {
        if (a[i].size() != b[i].size()) {
            cerr << "Row " << i << " has different sizes in the two 2D vectors.\n";
            cerr << "Parallel and Sequential versions don't return the same result\n";
            return;
        }

        for (size_t j = 0; j < a[i].size(); ++j) {
            if (a[i][j] != b[i][j]) {
                cerr << "Mismatch found at row " << i << ", column " << j << ".\n";
                cerr << "Parallel and Sequential versions don't return the same result\n";
                return;
            }
        }
    }

    cerr << "Parallel and Sequential versions return the same result\n";
}

// Deterministic-mode toggle (defined here, referenced from graph generation via
// utils/graph_utils.h). Set to true when the trailing --deterministic flag is
// supplied.
bool g_deterministic = false;

// Emit the single-source result to STDOUT, one line per field.
//
//   dist <d_0> <d_1> ... <d_{n-1}>   integer distances, -1 for unreachable
//   pred <p_0> <p_1> ... <p_{n-1}>   predecessor ids, -1 for unreachable/source
//   agg <double>                     floating-point aggregate, setprecision(17)
//   bkt <uint64>                     rolling hash over the reachable node ids
static void emitDistPred(const vector<int>& dist, const vector<int>& pred,
                         int nodes, int numThreads) {
    cout << "dist";
    for (int i = 0; i < nodes; ++i) {
        if (dist[i] == INF_INT)
            cout << " -1";
        else
            cout << " " << dist[i];
    }
    cout << "\n";

    cout << "pred";
    for (int i = 0; i < nodes; ++i) {
        if (dist[i] == INF_INT)
            cout << " -1";
        else
            cout << " " << pred[i];
    }
    cout << "\n";

    // ---- agg: floating-point aggregate over reachable distances ----
    double agg = 0.0;
    if (g_deterministic) {
        for (int v = 0; v < nodes; ++v) {
            if (dist[v] != INF_INT)
                agg += sqrt((double)dist[v]);
        }
    } else {
        #pragma omp parallel for reduction(+:agg) num_threads(numThreads)
        for (int v = 0; v < nodes; ++v) {
            if (dist[v] != INF_INT)
                agg += sqrt((double)dist[v]);
        }
    }
    cout << "agg " << setprecision(17) << agg << "\n";

    // ---- bkt: rolling hash over the reachable node ids ----
    unsigned long long bkt = 1469598103934665603ULL;
    if (g_deterministic) {
        for (int v = 0; v < nodes; ++v) {
            if (dist[v] != INF_INT)
                bkt = bkt * 1099511628211ULL + (unsigned long long)v;
        }
    } else {
        unordered_map<int, int> reached;
        #pragma omp parallel for num_threads(numThreads)
        for (int v = 0; v < nodes; ++v) {
            if (dist[v] != INF_INT) {
                #pragma omp critical
                {
                    reached[v] = dist[v];
                }
            }
        }
        for (const auto& kv : reached) {
            bkt = bkt * 1099511628211ULL + (unsigned long long)kv.first;
        }
    }
    cout << "bkt " << bkt << "\n";
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        cerr << "Usage: " << argv[0] << " D/B/F/J/BD/S <num_nodes> <num_threads>" << endl;
        return 1;
    }

    string algorithm = argv[1];
    int numNodes = atoi(argv[2]);
    int numThreads = atoi(argv[3]);

    // Generate and load graph
    bool pos_graph = 0;

    //to Generate only positive edges
	pos_graph = 1;

    //Sparsity factor - can be varied to generate sparse graph
    int sparsity_factor = 2;

    generateGraph(numNodes, "graph.txt", pos_graph, sparsity_factor);
    vector<vector<pair<int, int>>> graph = loadGraph("graph.txt", numNodes);

    int source = 0;
    int target = rand() % numNodes;

    double start, end;

    if (algorithm == "B") {
        cerr << "Running Bellman-Ford Algorithm Sequential\n";
        vector<int> seqPred;
        start = omp_get_wtime();
        vector<int> b_dist1 = bellmanFord(numNodes, graph, source, seqPred);
		end = omp_get_wtime();

        cerr << fixed << setprecision(8) << "Time Taken:" << (end - start) << endl;

        cerr << "Running Bellman-Ford Algorithm Parallel\n";
        vector<int> parPred;
        start = omp_get_wtime();
        vector<int> b_dist2 = parallelBellmanFord(numNodes, graph, source, numThreads, parPred);
        end = omp_get_wtime();

        checkEquality(b_dist1, b_dist2);

        cerr << fixed << setprecision(8) << "Time Taken:" << (end - start) << endl;

        emitDistPred(b_dist2, parPred, numNodes, numThreads);
    }
    else if (algorithm == "F") {
        cerr << "Running Floyd-Warshall Algorithm Sequential\n";
        vector<vector<int>> adjMatrix = convertToMatrix(graph, numNodes); // Convert graph to matrix format
        vector<vector<int>> seqPred;
        start = omp_get_wtime();
        vector<vector<int>> f_dist1 = floydWarshall(adjMatrix, seqPred);
        end = omp_get_wtime();
        cerr << fixed << setprecision(8) << "Time Taken:" << (end - start) << endl;
        cerr << "Running Floyd-Warshall Algorithm Parallel\n";
        vector<vector<int>> adjMatrix2 = convertToMatrix(graph, numNodes);
        vector<vector<int>> parPred;
        start = omp_get_wtime();
        vector<vector<int>> f_dist2 = parallelFloydWarshall(adjMatrix2, numThreads, parPred);
        end = omp_get_wtime();
        check2dEquality(f_dist1,f_dist2);
        cerr << fixed << setprecision(8) << "Time Taken:" << (end - start) << endl;

        // Single-source view: emit the source row.
        vector<int> rowDist(numNodes), rowPred(numNodes);
        for (int j = 0; j < numNodes; ++j) {
            rowDist[j] = f_dist2[source][j];
            rowPred[j] = parPred[source][j];
        }
        emitDistPred(rowDist, rowPred, numNodes, numThreads);
    }
    else if (algorithm == "J") {
        cerr << "Running Johnsons Algorithm Sequential\n";
        vector<tuple<int, int, int>> edges = convertToEdgeList(graph);
        vector<vector<int>> seqPred;
        start = omp_get_wtime();
        vector<vector<int>> j_dist1 = johnsons(numNodes, edges, seqPred);
        end = omp_get_wtime();
        cerr << fixed << setprecision(8) << "Time Taken:" << (end - start) << endl;
        cerr << "Running Johnsons Algorithm Parallel\n";
        vector<vector<int>> parPred;
        start = omp_get_wtime();
        vector<vector<int>> j_dist2 = johnsonsParallel(numNodes, edges, numThreads, parPred);
        end = omp_get_wtime();
        check2dEquality(j_dist1, j_dist2);
        cerr << fixed << setprecision(8) << "Time Taken:" << (end - start) << endl;

        // Single-source view: emit the source row.
        vector<int> rowDist(numNodes), rowPred(numNodes);
        for (int j = 0; j < numNodes; ++j) {
            rowDist[j] = j_dist2[source][j];
            rowPred[j] = parPred[source][j];
        }
        emitDistPred(rowDist, rowPred, numNodes, numThreads);
    }
    else if (algorithm == "D") {
        cerr << "Running Dijkstra Algorithm Sequential\n";
        vector<int> seqPred;
        start = omp_get_wtime();
        vector<int> d_dist1 = dijkstra(numNodes, graph, source, seqPred);
        end = omp_get_wtime();
        cerr << fixed << setprecision(8) << "Time Taken:" << (end - start) << endl;

        cerr << "Running Dijkstra Algorithm Parallel\n";
        vector<int> parPred;
        start = omp_get_wtime();
        vector<int> d_dist2 = parallelDijkstra(numNodes, graph, source, numThreads, parPred);
        end = omp_get_wtime();
        checkEquality(d_dist1, d_dist2);
        cerr << fixed << setprecision(8) << "Time Taken:" << (end - start) << endl;

        emitDistPred(d_dist2, parPred, numNodes, numThreads);
    }
    else if (algorithm == "BD") {
        cerr << "Running Bidirectional Dijkstra Algorithm Sequential\n";
        vector<int> seqPred;
        start = omp_get_wtime();
        vector<int> bd_dist1 = bidirectionalDijkstra(numNodes, graph, source, target, seqPred);
        end = omp_get_wtime();
        cerr << fixed << setprecision(8) << "Time Taken:" << (end - start) << endl;

        cerr << "Running Bidirectional Dijkstra Algorithm Parallel\n";
        vector<int> parPred;
        start = omp_get_wtime();
        vector<int> bd_dist2 = parallelBidirectionalDijkstra(numNodes, graph, source, target, numThreads, parPred);
        end = omp_get_wtime();
        checkEquality(bd_dist1, bd_dist2);
        cerr << fixed << setprecision(8) << "Time Taken:" << (end - start) << endl;

        emitDistPred(bd_dist2, parPred, numNodes, numThreads);
    }
    else if (algorithm == "S") {
        cerr << "Running Delta-Stepping Sequential\n";
        int delta = 2;
        vector<int> seqPred;
        start = omp_get_wtime();
        vector<int> ds1 = deltaStepping(numNodes, graph, source, delta, seqPred);
        end = omp_get_wtime();
        cerr << fixed << setprecision(8) << "Time Taken: " << (end - start) << "\n";

        cerr << "Running Delta-Stepping Parallel\n";
        vector<int> parPred;
        start = omp_get_wtime();
        vector<int> ds2 = deltaSteppingParallel(numNodes, graph, source, delta, numThreads, parPred);
        end = omp_get_wtime();
        checkEquality(ds1, ds2);
        cerr << fixed << setprecision(8) << "Time Taken: " << (end - start) << "\n";

        emitDistPred(ds2, parPred, numNodes, numThreads);
    }
    else {
        cerr << "Unknown algorithm: " << algorithm << endl;
        return 1;
    }

    return 0;
}
