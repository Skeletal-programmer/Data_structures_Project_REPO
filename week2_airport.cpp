#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cctype>
#include <limits>

using namespace std;


// data structures

struct Flight {
    int destination;
    int distance;
};

struct Airport {
    string code;
    string city;
    vector<Flight> outgoing;
};

struct FlightRecord {
    string origin;
    string destination;
    string originCity;
    string destinationCity;
    int distance;
};

// Custom FIFO queeu
class AirportQueue {
private:
    vector<int> items;
    size_t frontIndex = 0;

public:
    void enqueue(int value) {
        items.push_back(value);
    }

    bool empty() const {
        return frontIndex >= items.size();
    }

    int dequeue() {
        if (empty()) {
            return -1;
        }

        return items[frontIndex++];
    }
};


// Custom binary min-heap for Dijikstra
struct HeapEntry {
    int airport;
    int distance;
};

class AirportMinHeap {
private:
    vector<HeapEntry> items;

    // Smaller distance first; alphabetical airport code on ties
    bool comesBefore(const HeapEntry& a, const HeapEntry& b,const vector<Airport>& airports) const {
        if (a.distance != b.distance) {
            return a.distance < b.distance;
        }

        return airports[a.airport].code <
               airports[b.airport].code;
    }

    void siftUp(int index, const vector<Airport>& airports) {
        while (index > 0) {
            int parent = (index - 1) / 2;

            if (!comesBefore(items[index], items[parent], airports)) {
                break;
            }

            swap(items[index], items[parent]);
            index = parent;
        }
    }

    void siftDown(int index, const vector<Airport>& airports) {
        int size = static_cast<int>(items.size());

        while (true) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int smallest = index;

            if (left < size &&
                comesBefore(items[left], items[smallest], airports)) {
                smallest = left;
            }

            if (right < size &&
                comesBefore(items[right], items[smallest], airports)) {
                smallest = right;
            }

            if (smallest == index) {
                break;
            }

            swap(items[index], items[smallest]);
            index = smallest;
        }
    }

public:
    bool empty() const {
        return items.empty();
    }

    void insert(const HeapEntry& entry,
                const vector<Airport>& airports) {
        items.push_back(entry);
        siftUp(static_cast<int>(items.size()) - 1, airports);
    }
    HeapEntry removeMin(const vector<Airport>& airports) {
        HeapEntry minimum = items.front();

        items[0] = items.back();
        items.pop_back();

        if (!items.empty()) {
            siftDown(0, airports);
        }
        return minimum;
    }
};


// CSV helpers

string trim(const string& value) {
    size_t start = value.find_first_not_of(" \t\r\n");

    if (start == string::npos) {
        return "";
    }

    size_t end = value.find_last_not_of(" \t\r\n");

    return value.substr(start, end - start + 1);
}

// Handles commas inside qouted CSV fields
vector<string> parseCSVLine(const string& line) {
    vector<string> fields;
    string field;
    bool insideQuotes = false;

    for (size_t i = 0; i < line.size(); i++) {
        char ch = line[i];

        if (ch == '"') {
            if (insideQuotes && i + 1 < line.size()
                && line[i + 1] == '"') {
                field += '"';
                i++;
            } else {
                insideQuotes = !insideQuotes;
            }
        } else if (ch == ',' && !insideQuotes) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field += ch;
        }
    }

    fields.push_back(trim(field));
    return fields;
}

bool parseInteger(const string& value, int& result) {
    try {
        size_t position = 0;
        int number = stoi(value, &position);

        if (position != value.size()) {
            return false;
        }

        result = number;
        return true;
    } catch (...) {
        return false;
    }
}

string uppercase(string value) {
    for (char& ch : value) {
        ch = static_cast<char>(
            toupper(static_cast<unsigned char>(ch))
        );
    }

    return value;
}

// Graph

class AirportGraph {
private:
    vector<Airport> airports;
    unordered_map<string, int> airportIndex;

    int addAirport(const string& code, const string& city) {
        auto found = airportIndex.find(code);

        if (found != airportIndex.end()) {
            if (airports[found->second].city.empty()) {
                airports[found->second].city = city;
            }

            return found->second;
        }

        int index = static_cast<int>(airports.size());

        Airport airport;
        airport.code = code;
        airport.city = city;

        airports.push_back(airport);
        airportIndex[code] = index;

        return index;
    }

    bool comesBefore(int first, int second) const {
        if (totalConnections(first) != totalConnections(second)) {
            return totalConnections(first) > totalConnections(second);
        }

        return airports[first].code < airports[second].code;
    }

    // Merge sort helper
    void merge(vector<int>& values,
               vector<int>& temporary,
               int left,
               int middle,
               int right) const {

        int i = left;
        int j = middle + 1;
        int k = left;

        while (i <= middle && j <= right) {
            if (comesBefore(values[i], values[j])) {
                temporary[k++] = values[i++];
            } else {
                temporary[k++] = values[j++];
            }
        }

        while (i <= middle) {
            temporary[k++] = values[i++];
        }

        while (j <= right) {
            temporary[k++] = values[j++];
        }

        for (int position = left; position <= right; position++) {
            values[position] = temporary[position];
        }
    }

    void mergeSort(vector<int>& values,
                   vector<int>& temporary,
                   int left,
                   int right) const {

        if (left >= right) {
            return;
        }

        int middle = left + (right - left) / 2;

        mergeSort(values, temporary, left, middle);
        mergeSort(values, temporary, middle + 1, right);

        merge(values, temporary, left, middle, right);
    }

    // Recursive DFS helper
    void dfsRecursive(int current,
                      vector<bool>& visited,
                      vector<int>& order) const {

        visited[current] = true;
        order.push_back(current);

        for (const Flight& flight : airports[current].outgoing) {
            int next = flight.destination;

            if (!visited[next]) {
                dfsRecursive(next, visited, order);
            }
        }
    }

public:
    bool loadCSV(const string& filename) {
        ifstream file(filename);

        if (!file.is_open()) {
            cout << "ERROR: Could not open " << filename << "\n";
            return false;
        }

        string line;
        int lineNumber = 0;
        int validRecords = 0;

        while (getline(file, line)) {
            lineNumber++;

            if (trim(line).empty()) {
                continue;
            }

            vector<string> fields = parseCSVLine(line);

            
            if (fields.size() < 5) {
                continue;
            }

            int distance;

            // Skips header row
            if (!parseInteger(fields[4], distance)) {
                continue;
            }

            if (distance < 0) {
                cout << "Skipping negative distance on line "
                     << lineNumber << "\n";
                continue;
            }

            string origin = uppercase(trim(fields[0]));
            string destination = uppercase(trim(fields[1]));

            if (origin.empty() || destination.empty()) {
                continue;
            }

            int from = addAirport(origin, fields[2]);
            int to = addAirport(destination, fields[3]);

            airports[from].outgoing.push_back({to, distance});

            validRecords++;
        }

        // Custom insertion sort: alphabetize outgoing neighbors.
        for (Airport& airport : airports) {
            for (size_t i = 1; i < airport.outgoing.size(); i++) {
                Flight current = airport.outgoing[i];
                size_t j = i;

                while (j > 0 &&
                        airports[airport.outgoing[j - 1].destination].code >
                        airports[current.destination].code) {
                    airport.outgoing[j] = airport.outgoing[j - 1];
                    j--;
                }

        airport.outgoing[j] = current;
            }
        }

        cout << "Loaded " << validRecords << " flight records.\n";
        cout << "Loaded " << airports.size() << " airports.\n";

        return validRecords > 0;
    }

    int findAirport(const string& code) const {
        auto found = airportIndex.find(uppercase(trim(code)));

        if (found == airportIndex.end()) {
            return -1;
        }

        return found->second;
    }

    string airportCode(int index) const {
        return airports[index].code;
    }

    int airportCount() const {
        return static_cast<int>(airports.size());
    }

    // BFS

    vector<int> BFS(int start,
                    vector<int>& parent,
                    vector<string>& queueTrace) const {

        vector<bool> visited(airports.size(), false);
        vector<int> order;

        parent.assign(airports.size(), -1);

        AirportQueue queue;

        visited[start] = true;
        queue.enqueue(start);

        queueTrace.push_back(
            "Enqueue " + airports[start].code
        );

        while (!queue.empty()) {
            int current = queue.dequeue();

            queueTrace.push_back(
                "Dequeue " + airports[current].code
            );

            order.push_back(current);

            for (const Flight& flight : airports[current].outgoing) {
                int next = flight.destination;

                if (!visited[next]) {
                    visited[next] = true;
                    parent[next] = current;

                    queue.enqueue(next);

                    queueTrace.push_back(
                        "Enqueue " + airports[next].code
                    );
                }
            }
        }

        return order;
    }

    // DFS

    vector<int> DFS(int start) const {
        vector<bool> visited(airports.size(), false);
        vector<int> order;

        dfsRecursive(start, visited, order);

        return order;
    }

    // Route reconstruction

    vector<int> reconstructRoute(int start,
                                 int destination,
                                 const vector<int>& parent) const {

        vector<int> route;

        if (start == destination) {
            route.push_back(start);
            return route;
        }

        if (parent[destination] == -1) {
            return route;
        }

        int current = destination;

        while (current != -1) {
            route.push_back(current);

            if (current == start) {
                break;
            }

            current = parent[current];
        }

        if (route.back() != start) {
            return {};
        }

        reverse(route.begin(), route.end());

        return route;
    }

    int routeDistance(const vector<int>& route) const {
        int totalDistance = 0;

        for (size_t i = 0; i + 1 < route.size(); i++) {
            int from = route[i];
            int to = route[i + 1];

            int bestDistance = numeric_limits<int>::max();

            for (const Flight& flight : airports[from].outgoing) {
                if (flight.destination == to) {
                    bestDistance = min(bestDistance, flight.distance);
                }
            }

            if (bestDistance != numeric_limits<int>::max()) {
                totalDistance += bestDistance;
            }
        }

        return totalDistance;
    }

    // Connection counts

    int outboundConnections(int index) const {
        return static_cast<int>(airports[index].outgoing.size());
    }

    int inboundConnections(int index) const {
        int count = 0;

        for (const Airport& airport : airports) {
            for (const Flight& flight : airport.outgoing) {
                if (flight.destination == index) {
                    count++;
                }
            }
        }

        return count;
    }

    int totalConnections(int index) const {
        return inboundConnections(index)
             + outboundConnections(index);
    }

    // Merge sort ranking

    vector<int> rankedAirports() const {
        vector<int> ranking;
        vector<int> temporary(airports.size());

        for (size_t i = 0; i < airports.size(); i++) {
            ranking.push_back(static_cast<int>(i));
        }

        if (!ranking.empty()) {
            mergeSort(
                ranking,
                temporary,
                0,
                static_cast<int>(ranking.size()) - 1
            );
        }

        return ranking;
    }

    // Display

    void printTraversal(const string& label,
                        const vector<int>& order) const {

        cout << "\n" << label << ":\n";

        for (size_t i = 0; i < order.size(); i++) {
            cout << airports[order[i]].code;

            if (i + 1 < order.size()) {
                cout << " -> ";
            }
        }

        cout << "\n";
    }

    void printParents(const vector<int>& parent) const {
        cout << "\nBFS Parent Table:\n";
        cout << "Airport\tParent\n";

        for (size_t i = 0; i < airports.size(); i++) {
            if (parent[i] != -1) {
                cout << airports[i].code << "\t"
                     << airports[parent[i]].code << "\n";
            }
        }
    }
    
    // Dijkstra: shortest-distance route
    vector<int> Dijkstra(int start,
                         int destination,
                         int& shortestDistance) const {

        const int INF = numeric_limits<int>::max();

        vector<int> distances(airports.size(), INF);
        vector<int> parent(airports.size(), -1);

        AirportMinHeap heap;

        // Start with fresh search state
        distances[start] = 0;
        heap.insert({start, 0}, airports);

        while (!heap.empty()) {
            HeapEntry current = heap.removeMin(airports);

            int airport = current.airport;
            int currentDistance = current.distance;

            // Ignore outdated heap entries
            if (currentDistance != distances[airport]) {
                continue;
            }

            // Stop only when destination removed as min
            if (airport == destination) {
                break;
            }

            // Outgoing flights already alphabetically ordered
            for (const Flight& flight : airports[airport].outgoing) {
                int next = flight.destination;

                // Prevent int overflow
                if (currentDistance > INF - flight.distance) {
                    continue;
                }

                int newDistance = currentDistance + flight.distance;

                // Update only when strictly shorter
                if (newDistance < distances[next]) {
                    distances[next] = newDistance;
                    parent[next] = airport;

                    heap.insert({next, newDistance}, airports);
                }
            }
        }

        shortestDistance = distances[destination];

        if (shortestDistance == INF) {
            return {};
        }

        return reconstructRoute(start, destination, parent);
    }




    void printRanking() const {
        vector<int> ranking = rankedAirports();

        cout << "\nAIRPORT CONNECTION RANKING\n";
        cout << "Airport\tInbound\tOutbound\tTotal\n";

        for (int index : ranking) {
            cout << airports[index].code << "\t"
                 << inboundConnections(index) << "\t"
                 << outboundConnections(index) << "\t\t"
                 << totalConnections(index) << "\n";
        }
    }

    void printQueueTrace(const vector<string>& trace) const {
        cout << "\nBFS QUEUE TRACE:\n";

        for (const string& action : trace) {
            cout << action << "\n";
        }
    }
};

// Main Program


int main(int argc, char* argv[]) {
    AirportGraph graph;

    string filename = (argc > 1) ? argv[1] : "airports.csv";

    cout << "AIRPORT ROUTE EXPLORER - FINAL PROJECT\n";
    cout << "=====================================\n";

    if (!graph.loadCSV(filename)) {
        cout << "Unable to load airport dataset.\n";
        return 1;
    }

    // Allows multiple route queries in one execution
    while (true) {
        string originCode;
        string destinationCode;

        cout << "\nEnter origin airport code: ";

        if (!(cin >> originCode)) {
            break;
        }

        cout << "Enter destination airport code: ";

        if (!(cin >> destinationCode)) {
            cout << "\nIncomplete route request.\n";
            break;
        }

        int start = graph.findAirport(originCode);
        int destination = graph.findAirport(destinationCode);

        // Invalid origin= report error & ask again
        if (start == -1) {
            cout << "\nERROR: Origin airport not found.\n";
            continue;
        }

        // Invalid destination = report error &ask again
        if (destination == -1) {
            cout << "\nERROR: Destination airport not found.\n";
            continue;
        }

        // BFS
        vector<int> parent;
        vector<string> queueTrace;

        vector<int> bfsOrder = graph.BFS(
            start,
            parent,
            queueTrace
        );

        graph.printTraversal("BFS TRAVERSAL", bfsOrder);
        graph.printQueueTrace(queueTrace);
        graph.printParents(parent);

        // DFS
        vector<int> dfsOrder = graph.DFS(start);

        graph.printTraversal("DFS TRAVERSAL", dfsOrder);

        // Fewest-flight route
        vector<int> route = graph.reconstructRoute(
            start,
            destination,
            parent
        );

        cout << "\nFEWEST-FLIGHT ROUTE:\n";

        if (route.empty()) {
            cout << "NO ROUTE FOUND from "
                 << originCode << " to " << destinationCode << ".\n";
        } else {
            for (size_t i = 0; i < route.size(); i++) {
                cout << graph.airportCode(route[i]);

                if (i + 1 < route.size()) {
                    cout << " -> ";
                }
            }

            cout << "\nFlights required: " << route.size() - 1;
            cout << "\nTotal distance: "
                 << graph.routeDistance(route) << "\n";
        }

        // Least-distance route using Dijkstra
        int shortestDistance;

        vector<int> shortestRoute = graph.Dijkstra(
            start,
            destination,
            shortestDistance
        );

        cout << "\nLEAST-DISTANCE ROUTE (DIJKSTRA):\n";

        if (shortestRoute.empty()) {
            cout << "NO ROUTE from "
                 << originCode << " to " << destinationCode << ".\n";
        } else {
            for (size_t i = 0; i < shortestRoute.size(); i++) {
                cout << graph.airportCode(shortestRoute[i]);

                if (i + 1 < shortestRoute.size()) {
                    cout << " -> ";
                }
            }

            cout << "\nFlights required: " << shortestRoute.size() - 1;
            cout << "\nTotal distance: " << shortestDistance << "\n";
        }
    }

    // Connection ranking
    graph.printRanking();
    cout << "\nProgram completed.\n";

    return 0;
}
