#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>
#include <limits>
#include <stdexcept>

using namespace std;

const double INF = numeric_limits<double>::infinity();

struct CSVRow {
    string from, to, heading;
    double distance, speed;
};

struct Edge {
    int to;
    string heading;
    double distance, speed;
};

// Splits CSV fields, preserving spaces and commas inside quoted names.
vector<string> parseCSV(const string& line) {
    vector<string> fields;
    string field;
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (c == ',' && !quoted) {
            fields.push_back(field);
            field.clear();
        } else {
            field += c;
        }
    }
    if (quoted) throw runtime_error("Unclosed CSV quote");
    fields.push_back(field);
    return fields;
}

bool validHeading(const string& s) {
    return s == "N" || s == "NE" || s == "E" || s == "SE" ||
           s == "S" || s == "SW" || s == "W" || s == "NW";
}

// R1: Read the actual headerless, five-column CSV.
vector<CSVRow> loadCSV(const string& filename) {
    ifstream file(filename);
    if (!file) throw runtime_error("Cannot open " + filename);
    vector<CSVRow> rows;
    string line;
    int lineNumber = 0;
    while (getline(file, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        try {
            vector<string> f = parseCSV(line);
            if (f.size() != 5 || f[0].empty() || f[1].empty() || !validHeading(f[2]))
                throw runtime_error("Invalid fields");
            size_t dEnd, sEnd;
            double d = stod(f[3], &dEnd);
            double s = stod(f[4], &sEnd);
            if (dEnd != f[3].size() || sEnd != f[4].size() ||
                !(d >= 0 && d < INF && s > 0 && s < INF))
                throw runtime_error("Invalid distance or speed");
            rows.push_back({f[0], f[1], f[2], d, s});
        } catch (const exception& e) {
            throw runtime_error("CSV line " + to_string(lineNumber) + ": " + e.what());
        }
    }
    if (rows.empty()) throw runtime_error("CSV contains no edges");
    return rows;
}

// R2: Manual insertion sort.
void insertionSort(vector<string>& names) {
    for (size_t i = 1; i < names.size(); ++i) {
        string key = names[i];
        size_t j = i;
        while (j > 0 && names[j - 1] > key) {
            names[j] = names[j - 1];
            --j;
        }
        names[j] = key;
    }
}

// R2: Duplicate names are adjacent after sorting.
void removeDuplicates(vector<string>& names) {
    if (names.empty()) return;
    size_t write = 1;
    for (size_t read = 1; read < names.size(); ++read) {
        if (names[read] != names[write - 1]) {
            names[write] = names[read];
            ++write;
        }
    }
    names.resize(write);
}

// R3: Manual binary search. Return -1 when no name matches.
int lookup(const vector<string>& names, const string& target) {
    int low = 0, high = static_cast<int>(names.size()) - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (names[mid] == target) return mid;
        if (names[mid] < target) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

struct Graph {
    vector<string> names;       // names[i] is vertex i
    vector<vector<Edge>> adj;  // adj[i] contains outgoing edges
};

// R2-R4: Collect names from BOTH fields, then build adjacency lists.
Graph buildGraph(const vector<CSVRow>& rows) {
    Graph g;
    for (const CSVRow& row : rows) {
        g.names.push_back(row.from);
        g.names.push_back(row.to);
    }
    insertionSort(g.names);
    removeDuplicates(g.names);
    g.adj.resize(g.names.size());
    for (const CSVRow& row : rows) {
        int from = lookup(g.names, row.from);
        int to = lookup(g.names, row.to);
        // The CSV already lists reverse edges; do not add them again.
        g.adj[from].push_back({to, row.heading, row.distance, row.speed});
    }
    return g;
}

struct HeapNode {
    int vertex;
    double priority;
};

// R8: Custom binary min-heap (no std::priority_queue or heap algorithms).
class MinHeap {
    vector<HeapNode> data;

    bool less(const HeapNode& a, const HeapNode& b) const {
        if (a.priority != b.priority) return a.priority < b.priority;
        return a.vertex < b.vertex; // deterministic tie-break
    }
    void exchange(size_t a, size_t b) {
        HeapNode temp = data[a];
        data[a] = data[b];
        data[b] = temp;
    }
public:
    bool empty() const { return data.empty(); }

    void push(HeapNode node) {
        data.push_back(node);
        size_t i = data.size() - 1;
        // Sift up.
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (!less(data[i], data[parent])) break;
            exchange(i, parent);
            i = parent;
        }
    }

    HeapNode pop() {
        if (empty()) throw runtime_error("Empty heap");
        HeapNode result = data[0];
        data[0] = data.back();
        data.pop_back();
        // Sift down.
        size_t i = 0;
        while (2 * i + 1 < data.size()) {
            size_t left = 2 * i + 1, right = left + 1;
            size_t smallest = left;
            if (right < data.size() && less(data[right], data[left]))
                smallest = right;
            if (!less(data[smallest], data[i])) break;
            exchange(i, smallest);
            i = smallest;
        }
        return result;
    }
};

struct SearchResult {
    vector<double> cost;
    vector<int> parent;
    vector<int> parentEdge; // index into adj[parent[v]] of the chosen edge
};

// R5: Dijkstra, with distance or time selected as the edge weight.
SearchResult dijkstra(const Graph& g, int source, bool fastest) {
    SearchResult r;
    r.cost.assign(g.names.size(), INF);
    r.parent.assign(g.names.size(), -1);
    r.parentEdge.assign(g.names.size(), -1);
    MinHeap heap;
    r.cost[source] = 0;
    heap.push({source, 0});

    while (!heap.empty()) {
        HeapNode node = heap.pop();
        int u = node.vertex;
        // An improved distance creates a new entry; ignore stale entries.
        if (node.priority > r.cost[u]) continue;

        for (size_t i = 0; i < g.adj[u].size(); ++i) {
            const Edge& e = g.adj[u][i];
            double weight = fastest ? e.distance / e.speed : e.distance;
            double candidate = r.cost[u] + weight;
            if (candidate < r.cost[e.to]) {
                r.cost[e.to] = candidate;
                r.parent[e.to] = u;
                r.parentEdge[e.to] = static_cast<int>(i);
                heap.push({e.to, candidate});
            }
        }
    }
    return r;
}

// R6: Walk backward through parents, then manually reverse the path.
vector<int> reconstructPath(const SearchResult& r, int source, int target) {
    vector<int> path;
    if (r.cost[target] == INF) return path;
    for (int v = target; v != -1; v = r.parent[v]) {
        path.push_back(v);
        if (v == source) break;
    }
    if (path.back() != source) return {};
    for (size_t i = 0; i < path.size() / 2; ++i) {
        size_t j = path.size() - 1 - i;
        int temp = path[i];
        path[i] = path[j];
        path[j] = temp;
    }
    return path;
}

void printRoute(const Graph& g, int source, int target, bool fastest) {
    SearchResult r = dijkstra(g, source, fastest);
    vector<int> path = reconstructPath(r, source, target);
    cout << '\n' << (fastest ? "Fastest" : "Shortest") << " route, "
         << g.names[source] << " to " << g.names[target] << ":\n";
    if (path.empty()) {
        cout << "No route exists.\n";
        return;
    }
    double distance = 0, time = 0;
    for (size_t i = 1; i < path.size(); ++i) {
        int u = path[i - 1], v = path[i];
        const Edge& e = g.adj[u][r.parentEdge[v]];
        cout << g.names[u] << ' ' << e.heading << ' '
             << fixed << setprecision(2) << e.distance << " m -> " << g.names[v] << '\n';
        distance += e.distance;
        time += e.distance / e.speed;
    }
    // Round once before splitting into minutes and seconds.
    long long seconds = static_cast<long long>(time + 0.5);
    cout << fixed << setprecision(2) << "Total distance: " << distance << " m\n"
         << setprecision(1) << "Total time: " << time << " s ("
         << seconds / 60 << " min " << seconds % 60 << " s)\n";
}

struct TourResult {
    vector<int> order; // indices into the local start/stops array
    double total = INF;
    int ordersChecked = 0;
};

// Matrix entry dist[i][j] is the shortest graph distance between stops.
vector<vector<double>> makeDistanceMatrix(const Graph& g, const vector<int>& stops) {
    size_t n = stops.size();
    vector<vector<double>> dist(n, vector<double>(n, INF));
    for (size_t i = 0; i < n; ++i) {
        SearchResult r = dijkstra(g, stops[i], false);
        for (size_t j = 0; j < n; ++j) dist[i][j] = r.cost[stops[j]];
    }
    return dist;
}

// R7: Enumerate all permutations of the stops, keeping start fixed at 0.
void enumerateTours(const vector<vector<double>>& dist, vector<bool>& used,
                    vector<int>& order, double cost, TourResult& best) {
    int last = order.back();
    if (order.size() == dist.size()) {
        ++best.ordersChecked;
        double total = cost + dist[last][0]; // return to start
        if (total < best.total) {
            best.total = total;
            best.order = order;
            best.order.push_back(0);
        }
        return;
    }
    for (size_t i = 1; i < dist.size(); ++i) {
        if (!used[i]) {
            used[i] = true;
            order.push_back(static_cast<int>(i));
            enumerateTours(dist, used, order, cost + dist[last][i], best);
            order.pop_back();
            used[i] = false;
        }
    }
}

TourResult bruteForceTour(const vector<vector<double>>& dist) {
    TourResult best;
    vector<bool> used(dist.size(), false);
    vector<int> order{0};
    used[0] = true;
    enumerateTours(dist, used, order, 0, best);
    return best;
}

// R7: Repeatedly visit the closest not-yet-selected stop.
TourResult nearestNeighborTour(const vector<vector<double>>& dist) {
    TourResult result;
    vector<bool> used(dist.size(), false);
    int current = 0;
    used[0] = true;
    result.order.push_back(0);
    result.total = 0;
    while (result.order.size() < dist.size()) {
        int next = -1;
        double closest = INF;
        for (size_t i = 1; i < dist.size(); ++i) {
            if (!used[i] && dist[current][i] < closest) {
                closest = dist[current][i];
                next = static_cast<int>(i);
            }
        }
        if (next == -1) return TourResult{};
        result.total += closest;
        result.order.push_back(next);
        used[next] = true;
        current = next;
    }
    result.total += dist[current][0];
    result.order.push_back(0);
    return result;
}

void printTourOrder(const Graph& g, const vector<int>& stops, const TourResult& tour) {
    for (size_t i = 0; i < tour.order.size(); ++i) {
        if (i > 0) cout << ", ";
        cout << g.names[stops[tour.order[i]]];
    }
    cout << '\n';
}

void printTours(const Graph& g, const vector<int>& stops) {
    vector<vector<double>> dist = makeDistanceMatrix(g, stops);
    TourResult optimal = bruteForceTour(dist);
    TourResult greedy = nearestNeighborTour(dist);
    cout << "\nTour from " << g.names[stops[0]] << ": ";
    for (size_t i = 1; i < stops.size(); ++i) {
        if (i > 1) cout << ", ";
        cout << g.names[stops[i]];
    }
    cout << '\n';
    if (optimal.total == INF) {
        cout << "No complete tour exists.\n";
        return;
    }
    cout << "Optimal: ";
    printTourOrder(g, stops, optimal);
    cout << fixed << setprecision(2) << "total " << optimal.total
         << " m (brute force: " << optimal.ordersChecked << " orders)\n";
    if (greedy.total == INF) {
        cout << "Nearest neighbor: no complete tour exists.\n";
        return;
    }
    cout << "Nearest neighbor: ";
    printTourOrder(g, stops, greedy);
    cout << fixed << setprecision(2) << "total " << greedy.total << " m\n";
    if (optimal.total > 0)
        cout << setprecision(3) << "Ratio: " << greedy.total / optimal.total << '\n';
    else
        cout << "Ratio: undefined (optimal distance is zero)\n";
}

// Input helpers use getline so building names can include spaces.
string prompt(const string& message) {
    cout << message;
    string input;
    if (!getline(cin, input)) throw ios_base::failure("End of input");
    return input;
}

int promptInt(const string& message, int low, int high) {
    while (true) {
        string input = prompt(message);
        try {
            size_t end;
            int value = stoi(input, &end);
            if (end == input.size() && value >= low && value <= high) return value;
        } catch (const exception&) {
            // Invalid integer: prompt again.
        }
        cout << "Enter an integer from " << low << " to " << high << ".\n";
    }
}

int promptVertex(const Graph& g, const string& message) {
    while (true) {
        string name = prompt(message);
        int i = lookup(g.names, name);
        if (i != -1) return i;
        cout << "Unknown name: " << name << ". Enter a name exactly as listed.\n";
    }
}

void routeQuery(const Graph& g) {
    int from = promptVertex(g, "From: ");
    int to = promptVertex(g, "To: ");
    int mode = promptInt("1. Shortest  2. Fastest: ", 1, 2);
    printRoute(g, from, to, mode == 2);
}

void tourQuery(const Graph& g) {
    vector<int> stops{promptVertex(g, "Start: ")};
    if (g.names.size() < 2) {
        cout << "No other vertices available.\n";
        return;
    }
    int maxStops = g.names.size() > 7 ? 7 : static_cast<int>(g.names.size()) - 1;
    int count = promptInt("Number of stops: ", 1, maxStops);
    for (int i = 1; i <= count; ++i) {
        while (true) {
            int stop = promptVertex(g, "Stop " + to_string(i) + ": ");
            bool duplicate = false;
            for (int previous : stops) {
                if (previous == stop) duplicate = true;
            }
            if (duplicate) cout << "That building is already in the tour. Choose another.\n";
            else {
                stops.push_back(stop);
                break;
            }
        }
    }
    printTours(g, stops);
}

int main(int argc, char* argv[]) {
    try {
        string filename = argc > 1 ? argv[1] : "fgcu_campus.csv";
        vector<CSVRow> rows = loadCSV(filename);
        Graph g = buildGraph(rows);
        cout << "FGCU Campus Route Planner\nLoaded " << g.names.size()
             << " vertices and " << rows.size() << " directed edges.\n";
        while (true) {
            cout << "\n1. Route query\n2. Tour query\n3. List vertices\n4. Exit\n";
            int choice = promptInt("Choice: ", 1, 4);
            if (choice == 1) routeQuery(g);
            else if (choice == 2) tourQuery(g);
            else if (choice == 3) {
                for (size_t i = 0; i < g.names.size(); ++i)
                    cout << i << ": " << g.names[i] << '\n';
            } else break;
        }
    } catch (const ios_base::failure&) {
        // End-of-input (for example, Ctrl+D or redirected input ending).
        cout << "\nInput ended.\n";
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
