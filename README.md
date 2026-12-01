# Design-Analysis-Project

FGCU Campus Route Planner

Source file: main.cpp
Dataset: fgcu_campus.csv
Language: C++20
Graph size: 80 vertices, 288 directed edges, 144 bidirectional connections.

Throughout this outline, V represents the number of unique vertices, E represents the number of directed edges, and k represents the number of requested tour stops, excluding the starting vertex. String comparisons are treated as constant-time operations for the complexity analysis.

# 1. Loading and Vertex List (R1, R2)
CSV parsing - parseCSV(): The parser traverses each line character by character, maintaining a Boolean flag indicating whether it is inside quotation marks. Commas are treated as field delimiters only when outside quotation marks, preserving names containing spaces or commas; parsing takes O(E) time assuming bounded record lengths.

File loading - loadCSV(): An input file stream reads each CSV record, validates the five fields, converts distance and speed into numeric values, and stores the information in a vector of CSVRow structures. Loading requires O(E) time and O(E) auxiliary space.

Vertex collection - buildGraph(): The program collects names from both the source and destination fields of every record, initially producing 2E=576 names. Collection requires O(E) time and O(E) temporary space.

Insertion sort - insertionSort(): Insertion sort maintains a sorted portion of the vector and inserts each subsequent name into its correct position by shifting larger elements to the right. Sorting 2E names requires O(E^2) worst-case time, O(E) best-case time, and O(1) auxiliary space.

Duplicate removal - removeDuplicates(): After sorting, identical names are adjacent, allowing read and write indices to compact the vector in a single traversal without additional searching. This requires O(E) time and O(1) auxiliary space, leaving a sorted list containing V=80 unique names.

# 2. Lookup (R3)
Binary search - lookup(): Binary search compares the requested building name with the midpoint of the sorted vertex vector and eliminates the half that cannot contain the target. It returns the corresponding vertex index or −1 if the name does not exist.

Running time: Because the vertex list is sorted, each comparison eliminates approximately half of the remaining search space, producing O(log V) worst-case time instead of the O(V) time required by linear search. The iterative implementation requires O(1) auxiliary space.

Input validation - promptVertex(): The function repeatedly calls lookup() until a valid building name is entered, displaying an error message for unknown names. Each lookup attempt requires O(log V) time.

# 3. Graph Representation (R4)
Adjacency list - The graph is represented using a vector of vectors, where each outer index corresponds to a vertex and its inner vector contains outgoing edges. Each edge stores the destination index, heading, distance, and speed.

Graph construction - buildGraph(): Each CSV record's source and destination names are converted into indices using binary search, after which the edge is appended to the source vertex's adjacency list. Constructing the adjacency lists requires O(V+Elog V) time after the vertex list has been prepared.

** An adjacency matrix would allocate a two-dimensional V * V array, with each cell representing the existence and attributes of an edge between two vertices. Although direct edge lookup takes O(1) time, enumerating a vertex's neighbors requires O(V) time.

Space comparison: At V=80 and E=288, the adjacency list requires 80 list descriptors and 288 edge records, whereas an adjacency matrix requires 6,400 cells. Only 4.5% of the 6,400 possible matrix positions contain edges, making the campus graph very sparse. An adjacency list is preferable because it avoids allocating storage for thousands of nonexistent edges and allows efficient neighbor traversal during Dijkstra's algorithm.

# 4. Shortest and Fastest Routes (R5, R6)
Algorithm - dijkstra(): Dijkstra's algorithm finds minimum-cost paths from a source vertex to all other reachable vertices in a graph with nonnegative edge weights. It initializes all costs to infinity except the source, repeatedly extracts the minimum-cost vertex from a priority queue, and relaxes its outgoing edges.

Relaxation: For each edge (u,v), the algorithm checks whether traveling through u produces a lower cost for reaching v. If d[u]+w(u,v)<d[v], the algorithm updates d[v], sets its predecessor pi[v]=u, and inserts the improved cost into the priority queue.

Running time: Using an adjacency list and a binary min-heap with lazy insertion, Dijkstra's algorithm requires O(V + Elog(E+1)) time and O(V+E) auxiliary space. For a connected simple graph, the running time can also be expressed as O((V+E)log V).

Comparison with BFS and Bellman-Ford: 
Although BFS has a lower asymptotic running time, it minimizes the number of edges traveled rather than total distance or time. Because campus paths have different weights, BFS cannot guarantee an optimal route. Bellman-Ford supports negative weights but repeatedly relaxes all edges for up to \(V-1\) iterations. Since campus distances and travel times are nonnegative, Dijkstra provides the required correctness with a more efficient running time.

Binary min-heap - MinHeap class: The priority queue is implemented manually using a vector of HeapNode structures, each containing a vertex index and its tentative cost. The heap maintains the minimum-priority element at its root by ensuring that each parent has a priority no greater than its children.

INSERT: A new element is appended to the vector and repeatedly exchanged with its parent until the min-heap property is restored, a process known as sifting up.

EXTRACT-MIN: The root is removed and replaced by the last element, which is repeatedly exchanged with its smaller child until the min-heap property is restored, a process known as sifting down.

Lazy insertion: Rather than implementing a separate DECREASE-KEY operation, dijkstra() inserts a new heap entry whenever a vertex's cost improves and ignores outdated entries when they are extracted. Consequently, the heap can contain up to O(E) entries rather than O(V).

INSERT and EXTRACT-MIN have a running time of O(log E), while IS-EMPTY, Comparisons, and Swaps all have a running time of O(1).

Weight Functions:
Shortest route - dijkstra(): When the fastest parameter is false, each edge is weighted by its distance in meters, minimizing the total physical distance traveled.

w(u,v)= distance(u,v)

Fastest route - dijkstra(): When fastest is true, each edge is weighted by its travel time in seconds, allowing longer paths to be selected when their greater travel speeds produce a lower total time.

w(u,v)=distance(u,v)/speed(u,v)

Running time: Both weight calculations require O(1) time per edge, so selecting either weight function does not change Dijkstra's asymptotic running time.

Path Reconstruction:
Predecessor arrays - SearchResult: The parent vector represents the predecessor array pi, while parentEdge stores the index of the specific edge used to reach each vertex. These arrays require O(V) space and allow the exact selected edge to be recovered in constant time.

Reconstruction - reconstructPath(): Beginning at the destination, the algorithm repeatedly follows pi[v] until reaching the source and then manually reverses the resulting vector. Reconstruction requires O(V) worst-case time and O(V) space.

Route output - printRoute(): The reconstructed path is traversed to print each leg's source, heading, distance, and destination while accumulating total distance and travel time. Printing and calculating the route totals require O(V) time.

Trace of the First Three EXTRACT-MIN Operations
Query: Shortest route from Holmes Hall to Library.

Initially, d[Holmes Hall]=0, all other costs are infinity, all predecessors are −1, and the priority queue contains only Holmes Hall.

EXTRACT-MIN #1 - Holmes Hall (0.00 m)

Relaxing Holmes Hall's outgoing edges initializes the following tentative distances and assigns Holmes Hall as their predecessor.

Vertex - Updated cost
Seidler Hall - 29.56 m
Edwards Hall - 51.77 m
Counseling Center - 54.96 m
Marieb Hall - 61.97 m
Lucas Hall - 62.85 m
Lutgert Hall - 97.48 m
Parking Lot 1 - 05.63 m

EXTRACT-MIN #2 - Seidler Hall (29.56 m)

Relaxing Seidler Hall's outgoing edges produces two successful cost updates; the remaining edges do not improve their destinations' existing costs.

Vertex - Updated cost - Predecessor
Merwin Hall - 83.89 m - Seidler Hall
Whitaker Hall - 87.51 m - Seidler Hall

EXTRACT-MIN #3 - Edwards Hall (51.77 m)

Relaxing Edwards Hall's outgoing edges discovers WGCU at a tentative cost of 135.41 m, while the remaining relaxation attempts fail to improve existing costs.

Vertex - Updated cost - Predecessor
WGCU - 135.41 m - Edwards Hall

Counseling Center would be extracted next because it has the lowest remaining tentative cost!

# 5. Campus Tour (R7)
5(a). Decision Version
Optimization problem: Given a weighted campus graph, a starting vertex, and \(k\) required stops, determine the minimum-distance closed tour that starts at the starting vertex, visits every required stop, and returns to the starting vertex.
Decision problem: Given the same inputs and a distance bound \(B\), determine whether there exists a tour visiting every required stop and returning to the starting vertex with a total distance less than or equal to \(B\). The decision version returns either yes or no.

5(b). Why the Problem Is in NP
Certificate: A certificate consists of an ordered sequence of the required stops, beginning and ending at the designated starting vertex. The sequence specifies a candidate tour whose total distance can be verified in polynomial time.
Verifier: The verifier checks that every required stop appears in the ordering and uses the shortest-path distance matrix to calculate the total tour distance and compare it against B. Verification requires O(k) time using a Boolean visitation array and a precomputed distance matrix, with the matrix itself computable in polynomial time.

5(c). Why the Problem Is NP-Hard
Known NP-complete problem: The undirected Hamiltonian Cycle Problem asks whether a graph contains a cycle that visits every vertex exactly once before returning to the starting vertex. This problem can be reduced in polynomial time to the generalized campus tour decision problem.
Reduction: Given an undirected graph G=(V,E), construct a complete weighted graph containing the same vertices, assigning a distance of 1 to edges present in G and a distance of 2 to edges absent from G. Select an arbitrary starting vertex, designate every other vertex as a required stop, and set the distance bound to B=V.
Correctness: A Hamiltonian cycle exists in the original graph if and only if the constructed graph contains a tour of total distance V, because such a tour must use exclusively edges of weight 1. The constructed weights satisfy the triangle inequality, so computing shortest-path distances does not invalidate the reduction.

The reduction requires O(V^2) construction time, demonstrating that the generalized campus tour decision problem is NP-hard. Since it is also in NP, its decision version is NP-complete, and its optimization version is NP-hard.

Important distinction: This classification applies to the generalized problem with an unrestricted number of stops. The actual program limits the number of stops to seven, bounding its permutation search to 5,040 orders.

5(d). Why Dijkstra Alone Does Not Solve TSP
Pairwise optimization: Dijkstra's algorithm determines the shortest path between individual vertices but does not determine the optimal order in which multiple required destinations should be visited. Selecting individually optimal paths does not guarantee that their overall ordering produces the minimum-distance tour.
Combinatorial complexity: Even after all pairwise shortest distances have been computed, there remain k! possible stop orderings to consider. Therefore, a separate tour optimization algorithm is necessary.

5(e). Implemented Tour Algorithms
Stop-to-stop distance matrix - makeDistanceMatrix(): Dijkstra's algorithm is executed once from the starting vertex and once from each required stop, storing the shortest distances between them in a (k+1)*(k+1) matrix. Construction requires O((k+1)(V+E)log V+k^2) time and O(k^2) space for the resulting matrix.

Brute force - bruteForceTour() and enumerateTours(): Recursive backtracking generates every permutation of the required stops using a Boolean visitation vector and a current-order vector, accumulating the distance incrementally. Each completed ordering includes the return distance to the starting vertex and replaces the current best tour if its total distance is smaller.

-------------------------------------------------------------------------------------------------------------------------------------------------------------------

Brute-force complexity: Exactly \(k!\) completed orders are evaluated, while the implemented recursion scans up to \(k\) candidate stops at each nonterminal call, giving \(O(k\cdot k!)\) worst-case time and \(O(k)\) auxiliary space, excluding the distance matrix.

Nearest neighbor - main.cpp, nearestNeighborTour(): Beginning at the starting vertex, the algorithm repeatedly scans the distance matrix to select the closest unvisited stop, marks it as visited, and eventually returns to the starting vertex. This greedy approach requires \(O(k^2)\) time and \(O(k)\) auxiliary space, excluding the distance matrix.

- Approximation ratio — main.cpp, printTours(): The program evaluates the quality of the nearest-neighbor result by dividing its total distance by the optimal brute-force distance. Calculating the ratio requires \(O(1)\) time, with a ratio of 1 indicating an optimal nearest-neighbor solution.


USE THIS -----> https://chatgpt.com/share/6b0dda6c-730c-83ea-9730-f76e58ebeb82



AI Disclaimer:

AI was used throughout the entire course of this project. Most importantly, ChatGPT was responsible for the writing of the program code. AI was further utilized to assist with running costs, testing and troubleshooting, as well as understanding of the material. One thing ChatGPT got wrong, however, had to do with an error I was receiving upon compilation. During initial testing, the program encountered a linker error reporting an undefined reference to WinMain, preventing the executable from being generated. ChatGPT struggled to diagnose the issue because it was certain there was some kind of typo in the CMakeLists.txt, or the program was missing the main function entirely, even though neither were the case. Replacing the CMake configuration regenerated the build instructions and resolved the issue, suggesting that an outdated object file or inconsistent build state prevented the linker from correctly locating the program's entry point. 
