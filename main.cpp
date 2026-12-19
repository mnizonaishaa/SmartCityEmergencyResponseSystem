#include <iostream>
#include <string>
#include <fstream>
using namespace std;

// =====================================================
// 1. CONSTANTS AND STRUCTURES
// =====================================================

const int LOCATIONS = 20;
const int MAX_INCIDENTS = 10005;
const int HASH_SIZE = 20011;
const int MAX_VEHICLES = 500;
const int MAX_QUEUE = 10005;
const int MAX_HISTORY = 10005;
const int MAX_NEIGHBORS = 10;
const int INF = 999999;

const int SLOT_EMPTY = -1;
const int SLOT_DELETED = -2;

struct Incident {
    int id;
    string type;
    int location;
    int priority;
    string status;
    int vehicleID;
};

struct Vehicle {
    int id;
    string type;
    int location;
    bool available;
};

struct History {
    int incidentID;
    int vehicleID;
    int distance;
    int next;
};

// =====================================================
// 2. GLOBAL ARRAYS
// =====================================================

Incident incidents[MAX_INCIDENTS];
int incidentCount = 0;
int hashTable[HASH_SIZE];

Vehicle vehicles[MAX_VEHICLES];
int vehicleCount = 0;

int vehicleQueue[MAX_VEHICLES];
int frontIdx = 0, rearIdx = -1, vehicleQueueCount = 0;

Incident priorityHeap[MAX_QUEUE];
int heapSize = 0;

string locationNames[LOCATIONS + 1];
int adjacencyMatrix[LOCATIONS + 1][LOCATIONS + 1];

int adjacencyList[LOCATIONS + 1][MAX_NEIGHBORS];
int roadDistance[LOCATIONS + 1][MAX_NEIGHBORS]; //it stores the road's distance. The roadOpen array stores its availability.
bool roadOpen[LOCATIONS + 1][MAX_NEIGHBORS];  //How many neighbours each location has (the used part of its row).
int degree[LOCATIONS + 1];

History history[MAX_HISTORY];
int historyCount = 0;
int historyHead = -1;
int historyTail = -1;

string dataFolder = "../Data/";

// Forward declarations
void displayLocations();
void saveAllData();

// Safe integer input helper for console
bool readInt(int &val) {
    if (!(cin >> val)) {
        cin.clear();
        cin.ignore(10000, '\n');
        return false;
    }
    return true;
}

// Safe string-to-int parser for file loading (never crashes on bad lines)
bool safeParseInt(const string &s, int &out) {
    if (s.empty()) return false;
    int start = 0;
    bool neg = false;
    if (s[0] == '-') {
        neg = true;
        start = 1;
        if (s.length() == 1) return false;
    }
    long long num = 0;
    for (int i = start; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        num = num * 10 + (s[i] - '0');
        if (num > 1000000000) return false;
    }
    out = neg ? -(int)num : (int)num;
    return true;
}

// =====================================================
// 3. INCIDENT PRIORITY & VEHICLE MATCHING HELPERS
// =====================================================

string getEmergencyType(int p) {
    switch (p) {
        case 1: return "Life-Threatening Medical Emergency";
        case 2: return "Fire Emergency";
        case 3: return "Major Traffic Accident";
        case 4: return "Infrastructure Failure";
        default: return "General Complaint";
    }
}

string getPreferredVehicleType(int priority) {
    switch (priority) {
        case 1: return "Ambulance";
        case 2: return "Fire Truck";
        case 3: return "Police Car";
        case 4: return "Rescue Van";
        default: return "Any";
    }
}

// =====================================================
// 4. HASH TABLE (LINEAR PROBING)
// =====================================================

int hashFunction(int id) {
    if (id < 0) id = -id;
    return id % HASH_SIZE;
}

int searchIncidentHash(int id) {
    int index = hashFunction(id);
    for (int i = 0; i < HASH_SIZE; i++) {
        int pos = (index + i) % HASH_SIZE;
        if (hashTable[pos] == SLOT_EMPTY)
            return -1;
        if (hashTable[pos] >= 0) {
            int record = hashTable[pos];
            if (incidents[record].id == id && incidents[record].status != "Deleted")
                return record;
        }
    }
    return -1;
}

bool insertIncident(Incident x) {
    if (incidentCount >= MAX_INCIDENTS)
        return false;
    if (searchIncidentHash(x.id) != -1)
        return false;

    int index = hashFunction(x.id);
    for (int i = 0; i < HASH_SIZE; i++) {
        int pos = (index + i) % HASH_SIZE;
        if (hashTable[pos] == SLOT_EMPTY || hashTable[pos] == SLOT_DELETED) {
            incidents[incidentCount] = x;
            hashTable[pos] = incidentCount;
            incidentCount++;
            return true;
        }
    }
    return false;
}

bool deleteIncidentHash(int id) {
    int index = hashFunction(id);
    for (int i = 0; i < HASH_SIZE; i++) {
        int pos = (index + i) % HASH_SIZE;
        if (hashTable[pos] == SLOT_EMPTY)
            return false;
        if (hashTable[pos] >= 0) {
            int record = hashTable[pos];
            if (incidents[record].id == id && incidents[record].status != "Deleted") {
                incidents[record].status = "Deleted";
                hashTable[pos] = SLOT_DELETED;
                return true;
            }
        }
    }
    return false;
}

// =====================================================
// 5. PRIORITY QUEUE - BINARY MIN HEAP
// =====================================================

void swapIncident(Incident &a, Incident &b) {
    Incident temp = a;
    a = b;
    b = temp;
}

void insertPriority(Incident x) {
    if (heapSize >= MAX_QUEUE) {
        cout << "Priority Queue is full!\n";
        return;
    }
    priorityHeap[heapSize] = x;
    int current = heapSize;
    heapSize++;

    while (current > 0) {
        int parent = (current - 1) / 2;
        if (priorityHeap[parent].priority <= priorityHeap[current].priority)
            break;
        swapIncident(priorityHeap[parent], priorityHeap[current]);
        current = parent;
    }
}

bool removePriority(Incident &result) {
    if (heapSize == 0)
        return false;

    result = priorityHeap[0];
    priorityHeap[0] = priorityHeap[heapSize - 1];
    heapSize--;

    int current = 0;
    while (true) {
        int left = 2 * current + 1;
        int right = 2 * current + 2;
        int smallest = current;

        if (left < heapSize &&
            priorityHeap[left].priority < priorityHeap[smallest].priority)
            smallest = left;

        if (right < heapSize &&
            priorityHeap[right].priority < priorityHeap[smallest].priority)
            smallest = right;

        if (smallest == current)
            break;

        swapIncident(priorityHeap[current], priorityHeap[smallest]);
        current = smallest;
    }
    return true;
}

// =====================================================
// 6. VEHICLE CIRCULAR QUEUE (WITH TYPE MATCHING)
// =====================================================

void enqueueVehicle(int id) {
    if (vehicleQueueCount >= MAX_VEHICLES)
        return;
    rearIdx = (rearIdx + 1) % MAX_VEHICLES;
    vehicleQueue[rearIdx] = id;
    vehicleQueueCount++;
}

bool dequeueVehicle(int &id) {
    if (vehicleQueueCount == 0)
        return false;
    id = vehicleQueue[frontIdx];
    frontIdx = (frontIdx + 1) % MAX_VEHICLES;
    vehicleQueueCount--;
    return true;
}

int searchVehicle(int id) {
    for (int i = 0; i < vehicleCount; i++) {
        if (vehicles[i].id == id)
            return i;
    }
    return -1;
}

// Dequeues the first vehicle matching preferredType; if none, takes earliest available
bool dequeueMatchingVehicle(const string &preferredType, int &selectedID, bool &exactMatch) {
    if (vehicleQueueCount == 0)
        return false;

    exactMatch = false;
    if (preferredType == "Any") {
        exactMatch = true;
        return dequeueVehicle(selectedID);
    }

    int count = vehicleQueueCount;
    int chosenID = -1;

    for (int i = 0; i < count; i++) {
        int currID;
        dequeueVehicle(currID);
        int idx = searchVehicle(currID);

        if (chosenID == -1 && idx != -1 && vehicles[idx].type == preferredType) {
            chosenID = currID;
            exactMatch = true;
        } else {
            enqueueVehicle(currID);
        }
    }

    if (chosenID != -1) {
        selectedID = chosenID;
        return true;
    }

    // Fallback: assign earliest available vehicle in FIFO order
    return dequeueVehicle(selectedID);
}

void addVehicle() {
    if (vehicleCount >= MAX_VEHICLES) {
        cout << "Vehicle storage is full!\n";
        return;
    }

    int id, location, type;
    cout << "Enter Vehicle ID: ";
    if (!readInt(id) || id < 0) {
        cout << "Invalid Vehicle ID!\n";
        return;
    }

    if (searchVehicle(id) != -1) {
        cout << "Vehicle ID already exists!\n";
        return;
    }

    displayLocations();
    cout << "Enter current location ID (1-20): ";
    if (!readInt(location) || location < 1 || location > LOCATIONS) {
        cout << "Invalid location!\n";
        return;
    }

    cout << "\n1. Ambulance\n2. Fire Truck\n3. Police Car\n4. Rescue Van\n";
    cout << "Select vehicle type: ";
    if (!readInt(type) || type < 1 || type > 4) {
        cout << "Invalid vehicle type!\n";
        return;
    }

    string name;
    if (type == 1) name = "Ambulance";
    else if (type == 2) name = "Fire Truck";
    else if (type == 3) name = "Police Car";
    else name = "Rescue Van";

    vehicles[vehicleCount].id = id;
    vehicles[vehicleCount].type = name;
    vehicles[vehicleCount].location = location;
    vehicles[vehicleCount].available = true;
    vehicleCount++;

    enqueueVehicle(id);
    saveAllData();
    cout << "Vehicle added and saved successfully!\n";
}

// =====================================================
// 7. GRAPH - CITY LOCATIONS AND ROADS
// =====================================================

void addRoad(int from, int to, int distance, bool isOpen = true) {
    if (from < 1 || from > LOCATIONS || to < 1 || to > LOCATIONS || distance <= 0)
        return;
    if (degree[from] >= MAX_NEIGHBORS || degree[to] >= MAX_NEIGHBORS)
        return;

    adjacencyMatrix[from][to] = isOpen ? distance : 0;
    adjacencyMatrix[to][from] = isOpen ? distance : 0;

    int a = degree[from];
    adjacencyList[from][a] = to;
    roadDistance[from][a] = distance;
    roadOpen[from][a] = isOpen;
    degree[from]++;

    int b = degree[to];
    adjacencyList[to][b] = from;
    roadDistance[to][b] = distance;
    roadOpen[to][b] = isOpen;
    degree[to]++;
}

void initializeDefaultCity() {
    locationNames[1] = "Central Hospital";
    locationNames[2] = "City Market";
    locationNames[3] = "Main Bus Station";
    locationNames[4] = "Fire Station";
    locationNames[5] = "University";
    locationNames[6] = "Police Headquarters";
    locationNames[7] = "Airport";
    locationNames[8] = "Railway Station";
    locationNames[9] = "Shopping Mall";
    locationNames[10] = "Residential Area A";
    locationNames[11] = "Residential Area B";
    locationNames[12] = "Industrial Zone";
    locationNames[13] = "Community Clinic";
    locationNames[14] = "Sports Complex";
    locationNames[15] = "City Hall";
    locationNames[16] = "Water Plant";
    locationNames[17] = "Power Station";
    locationNames[18] = "Harbor";
    locationNames[19] = "Emergency Control Center";
    locationNames[20] = "North Park";

    for (int i = 1; i <= LOCATIONS; i++) {
        degree[i] = 0;
        for (int j = 1; j <= LOCATIONS; j++)
            adjacencyMatrix[i][j] = 0;
    }

    // Exact 35 two-way weighted roads (R1-R35) from Report Section 3.3
    addRoad(1, 2, 5);   addRoad(1, 3, 3);   addRoad(1, 4, 6);
    addRoad(2, 3, 2);   addRoad(2, 5, 4);   addRoad(2, 9, 7);
    addRoad(3, 6, 5);   addRoad(3, 8, 6);   addRoad(4, 6, 3);
    addRoad(4, 13, 8);  addRoad(5, 9, 3);   addRoad(5, 10, 6);
    addRoad(6, 7, 9);   addRoad(6, 15, 4);  addRoad(7, 8, 5);
    addRoad(7, 18, 12); addRoad(8, 9, 4);   addRoad(8, 14, 7);
    addRoad(9, 10, 2);  addRoad(9, 14, 5);  addRoad(10, 11, 3);
    addRoad(10, 12, 8); addRoad(11, 12, 4); addRoad(11, 20, 6);
    addRoad(12, 16, 5); addRoad(12, 17, 7); addRoad(13, 15, 5);
    addRoad(13, 19, 4); addRoad(14, 15, 3); addRoad(14, 20, 6);
    addRoad(15, 19, 2); addRoad(16, 17, 3); addRoad(16, 18, 6);
    addRoad(17, 18, 4); addRoad(19, 20, 8);
}

void displayLocations() {
    cout << "\n===== CITY LOCATIONS =====\n";
    for (int i = 1; i <= LOCATIONS; i++) {
        cout << "L" << i << " - " << locationNames[i] << '\n';
    }
}

void displayAdjacencyList() {
    cout << "\n===== ADJACENCY LIST =====\n";
    for (int i = 1; i <= LOCATIONS; i++) {
        cout << "L" << i << ": ";
        for (int j = 0; j < degree[i]; j++) {
            cout << "L" << adjacencyList[i][j]
                 << " (" << roadDistance[i][j] << " km";
            if (!roadOpen[i][j])
                cout << ", CLOSED";
            cout << ") ";
        }
        cout << '\n';
    }
}

void displayAdjacencyMatrix() {
    cout << "\n===== ADJACENCY MATRIX =====\n";
    cout << "    ";
    for (int i = 1; i <= LOCATIONS; i++)
        cout << i << '\t';
    cout << '\n';

    for (int i = 1; i <= LOCATIONS; i++) {
        cout << "L" << i << (i < 10 ? "  " : " ");
        for (int j = 1; j <= LOCATIONS; j++)
            cout << adjacencyMatrix[i][j] << '\t';
        cout << '\n';
    }
}

// =====================================================
// 8. SAFE FILE PERSISTENCE (DATA/*.TXT)
// =====================================================

void detectDataFolder() {
    ofstream test("../Data/locations.txt", ios::app);
    if (test.is_open()) {
        dataFolder = "../Data/";
        test.close();
        return;
    }
    ofstream testLocal("Data/locations.txt", ios::app);
    if (testLocal.is_open()) {
        dataFolder = "Data/";
        testLocal.close();
        return;
    }
    dataFolder = "";
}

void saveLocationsAndRoads() {
    ofstream locOut(dataFolder + "locations.txt");
    if (locOut.is_open()) {
        for (int i = 1; i <= LOCATIONS; i++) {
            locOut << i << "|" << locationNames[i] << '\n';
        }
        locOut.close();
    }

    ofstream roadOut(dataFolder + "roads.txt");
    if (roadOut.is_open()) {
        for (int u = 1; u <= LOCATIONS; u++) {
            for (int j = 0; j < degree[u]; j++) {
                int v = adjacencyList[u][j];
                if (u < v) {
                    roadOut << u << " " << v << " "
                            << roadDistance[u][j] << " "
                            << (roadOpen[u][j] ? 1 : 0) << '\n';
                }
            }
        }
        roadOut.close();
    }
}

void saveAllData() {
    saveLocationsAndRoads();

    ofstream vehOut(dataFolder + "vehicles.txt");
    if (vehOut.is_open()) {
        for (int i = 0; i < vehicleCount; i++) {
            vehOut << vehicles[i].id << "|"
                   << vehicles[i].type << "|"
                   << vehicles[i].location << "|"
                   << (vehicles[i].available ? 1 : 0) << '\n';
        }
        vehOut.close();
    }

    ofstream incOut(dataFolder + "incidents.txt");
    if (incOut.is_open()) {
        for (int i = 0; i < incidentCount; i++) {
            if (incidents[i].status == "Deleted") continue;
            incOut << incidents[i].id << "|"
                   << incidents[i].type << "|"
                   << incidents[i].location << "|"
                   << incidents[i].priority << "|"
                   << incidents[i].status << "|"
                   << incidents[i].vehicleID << '\n';
        }
        incOut.close();
    }

    ofstream histOut(dataFolder + "history.txt");
    if (histOut.is_open()) {
        int curr = historyHead;
        while (curr != -1) {
            histOut << history[curr].incidentID << " "
                    << history[curr].vehicleID << " "
                    << history[curr].distance << '\n';
            curr = history[curr].next;
        }
        histOut.close();
    }
}

void addHistoryNode(int incidentID, int vehicleID, int distance) {
    if (historyCount >= MAX_HISTORY) return;
    int index = historyCount;
    history[index].incidentID = incidentID;
    history[index].vehicleID = vehicleID;
    history[index].distance = distance;
    history[index].next = -1;

    if (historyHead == -1) {
        historyHead = index;
        historyTail = index;
    } else {
        history[historyTail].next = index;
        historyTail = index;
    }
    historyCount++;
}

void loadAllData() {
    initializeDefaultCity();

    // 1. Load Roads safely
    ifstream roadIn(dataFolder + "roads.txt");
    if (roadIn.is_open() && roadIn.peek() != ifstream::traits_type::eof()) {
        for (int i = 1; i <= LOCATIONS; i++) {
            degree[i] = 0;
            for (int j = 1; j <= LOCATIONS; j++)
                adjacencyMatrix[i][j] = 0;
        }
        int u, v, dist, openFlag;
        while (roadIn >> u >> v >> dist >> openFlag) {
            if (u >= 1 && u <= LOCATIONS && v >= 1 && v <= LOCATIONS &&
                dist > 0 && (openFlag == 0 || openFlag == 1)) {
                addRoad(u, v, dist, openFlag == 1);
            }
        }
        roadIn.close();
    }

    // 2. Load Vehicles safely with bounds & parse validation
    ifstream vehIn(dataFolder + "vehicles.txt");
    bool loadedVehicles = false;
    if (vehIn.is_open() && vehIn.peek() != ifstream::traits_type::eof()) {
        string line;
        while (getline(vehIn, line) && vehicleCount < MAX_VEHICLES) {
            if (line.empty()) continue;
            size_t p1 = line.find('|');
            size_t p2 = (p1 != string::npos) ? line.find('|', p1 + 1) : string::npos;
            size_t p3 = (p2 != string::npos) ? line.find('|', p2 + 1) : string::npos;
            if (p1 == string::npos || p2 == string::npos || p3 == string::npos)
                continue;

            int id, loc, avail;
            string vType = line.substr(p1 + 1, p2 - p1 - 1);
            if (!safeParseInt(line.substr(0, p1), id) ||
                !safeParseInt(line.substr(p2 + 1, p3 - p2 - 1), loc) ||
                !safeParseInt(line.substr(p3 + 1), avail)) {
                continue;
            }
            if (id < 0 || loc < 1 || loc > LOCATIONS || vType.empty() || searchVehicle(id) != -1)
                continue;

            vehicles[vehicleCount].id = id;
            vehicles[vehicleCount].type = vType;
            vehicles[vehicleCount].location = loc;
            vehicles[vehicleCount].available = (avail == 1);

            if (vehicles[vehicleCount].available)
                enqueueVehicle(vehicles[vehicleCount].id);
            vehicleCount++;
            loadedVehicles = true;
        }
        vehIn.close();
    }

    if (!loadedVehicles) {
        vehicles[0] = {201, "Ambulance", 1, true};
        vehicles[1] = {202, "Fire Truck", 4, true};
        vehicles[2] = {203, "Police Car", 6, true};
        vehicles[3] = {204, "Ambulance", 13, true};
        vehicles[4] = {205, "Rescue Van", 19, true};
        vehicleCount = 5;
        for (int i = 0; i < vehicleCount; i++)
            enqueueVehicle(vehicles[i].id);
    }

    // 3. Load Incidents safely with bounds & parse validation
    ifstream incIn(dataFolder + "incidents.txt");
    if (incIn.is_open() && incIn.peek() != ifstream::traits_type::eof()) {
        string line;
        while (getline(incIn, line) && incidentCount < MAX_INCIDENTS) {
            if (line.empty()) continue;
            size_t p1 = line.find('|');
            size_t p2 = (p1 != string::npos) ? line.find('|', p1 + 1) : string::npos;
            size_t p3 = (p2 != string::npos) ? line.find('|', p2 + 1) : string::npos;
            size_t p4 = (p3 != string::npos) ? line.find('|', p3 + 1) : string::npos;
            size_t p5 = (p4 != string::npos) ? line.find('|', p4 + 1) : string::npos;
            if (p5 == string::npos) continue;

            Incident x;
            x.type = line.substr(p1 + 1, p2 - p1 - 1);
            x.status = line.substr(p4 + 1, p5 - p4 - 1);

            if (!safeParseInt(line.substr(0, p1), x.id) ||
                !safeParseInt(line.substr(p2 + 1, p3 - p2 - 1), x.location) ||
                !safeParseInt(line.substr(p3 + 1, p4 - p3 - 1), x.priority) ||
                !safeParseInt(line.substr(p5 + 1), x.vehicleID)) {
                continue;
            }
            if (x.id < 0 || x.location < 1 || x.location > LOCATIONS ||
                x.priority < 1 || x.priority > 5) {
                continue;
            }

            if (insertIncident(x) && x.status == "Pending") {
                insertPriority(x);
            }
        }
        incIn.close();
    }

    // 4. Load History safely
    ifstream histIn(dataFolder + "history.txt");
    if (histIn.is_open() && histIn.peek() != ifstream::traits_type::eof()) {
        int incId, vehId, dist;
        while (histIn >> incId >> vehId >> dist && historyCount < MAX_HISTORY) {
            if (incId >= 0 && vehId >= 0 && dist >= 0) {
                addHistoryNode(incId, vehId, dist);
            }
        }
        histIn.close();
    }

    saveAllData();
}

// =====================================================
// 9. ROAD AVAILABILITY
// =====================================================

void changeRoadStatus() {
    int from, to, choice;
    displayLocations();

    cout << "Enter first location ID: ";
    if (!readInt(from)) { cout << "Invalid input!\n"; return; }

    cout << "Enter second location ID: ";
    if (!readInt(to)) { cout << "Invalid input!\n"; return; }

    if (from < 1 || from > LOCATIONS || to < 1 || to > LOCATIONS) {
        cout << "Invalid location IDs!\n";
        return;
    }

    cout << "1. Close road\n2. Reopen road\nSelect: ";
    if (!readInt(choice) || (choice != 1 && choice != 2)) {
        cout << "Invalid choice!\n";
        return;
    }

    bool found = false;
    int dist = 0;

    for (int i = 0; i < degree[from]; i++) {
        if (adjacencyList[from][i] == to) {
            roadOpen[from][i] = (choice == 2);
            dist = roadDistance[from][i];
            found = true;
        }
    }

    for (int i = 0; i < degree[to]; i++) {
        if (adjacencyList[to][i] == from)
            roadOpen[to][i] = (choice == 2);
    }

    if (found) {
        adjacencyMatrix[from][to] = (choice == 2) ? dist : 0;
        adjacencyMatrix[to][from] = (choice == 2) ? dist : 0;
        saveAllData();
        cout << "Road status updated and saved!\n";
    } else {
        cout << "No direct road exists between these locations.\n";
    }
}

// =====================================================
// 10. DIJKSTRA SHORTEST ROUTE
// =====================================================

bool dijkstra(int source, int destination,
              int path[], int &pathLength, int &totalDistance) {

    int distance[LOCATIONS + 1];
    int parent[LOCATIONS + 1];
    bool visited[LOCATIONS + 1];

    pathLength = 0;
    totalDistance = -1;

    if (source < 1 || source > LOCATIONS ||
        destination < 1 || destination > LOCATIONS)
        return false;

    for (int i = 1; i <= LOCATIONS; i++) {
        distance[i] = INF;
        parent[i] = -1;
        visited[i] = false;
    }

    distance[source] = 0;

    for (int count = 1; count <= LOCATIONS; count++) {
        int u = -1;
        int minimum = INF;

        for (int i = 1; i <= LOCATIONS; i++) {
            if (!visited[i] && distance[i] < minimum) {
                minimum = distance[i];
                u = i;
            }
        }

        if (u == -1) break;
        visited[u] = true;
        if (u == destination) break;

        for (int i = 0; i < degree[u]; i++) {
            int v = adjacencyList[u][i];
            if (!roadOpen[u][i] || visited[v]) continue;

            int newDistance = distance[u] + roadDistance[u][i];
            if (newDistance < distance[v]) {
                distance[v] = newDistance;
                parent[v] = u;
            }
        }
    }

    if (distance[destination] == INF)
        return false;

    totalDistance = distance[destination];

    int temp[LOCATIONS + 1];
    int count = 0;
    int current = destination;

    while (current != -1) {
        temp[count++] = current;
        current = parent[current];
    }

    for (int i = count - 1; i >= 0; i--) {
        path[pathLength++] = temp[i];
    }
    return true;
}

void findRoute() {
    int source, destination;
    displayLocations();

    cout << "Enter starting location (1-20): ";
    if (!readInt(source)) { cout << "Invalid input!\n"; return; }

    cout << "Enter destination location (1-20): ";
    if (!readInt(destination)) { cout << "Invalid input!\n"; return; }

    int path[LOCATIONS + 1];
    int pathLength, distance;

    if (dijkstra(source, destination, path, pathLength, distance)) {
        cout << "\nShortest Route:\n";
        for (int i = 0; i < pathLength; i++) {
            cout << "L" << path[i];
            if (i < pathLength - 1) cout << " -> ";
        }
        cout << "\nTotal Distance: " << distance << " km\n";
    } else {
        cout << "No available route found!\n";
    }
}

// =====================================================
// 11. REGISTER, DELETE & PROCESS INCIDENTS
// =====================================================

void registerIncident() {
    Incident x;
    cout << "Enter Incident ID: ";
    if (!readInt(x.id) || x.id < 0) {
        cout << "Invalid Incident ID!\n";
        return;
    }

    if (searchIncidentHash(x.id) != -1) {
        cout << "Incident ID already exists!\n";
        return;
    }

    displayLocations();
    cout << "Enter location ID (1-20): ";
    if (!readInt(x.location) || x.location < 1 || x.location > LOCATIONS) {
        cout << "Invalid location!\n";
        return;
    }

    cout << "\nEmergency Categories:\n";
    cout << "1. Life-Threatening Medical Emergency\n";
    cout << "2. Fire Emergency\n";
    cout << "3. Major Traffic Accident\n";
    cout << "4. Infrastructure Failure\n";
    cout << "5. General Complaint\n";
    cout << "Select priority (1-5): ";

    if (!readInt(x.priority) || x.priority < 1 || x.priority > 5) {
        cout << "Invalid priority!\n";
        return;
    }

    x.type = getEmergencyType(x.priority);
    x.status = "Pending";
    x.vehicleID = -1;

    if (insertIncident(x)) {
        insertPriority(x);
        saveAllData();
        cout << "\nIncident registered and saved successfully!\n";
        cout << "Emergency Type: " << x.type << '\n';
        cout << "Priority: " << x.priority << '\n';
    } else {
        cout << "Could not register incident.\n";
    }
}

void removeIncidentRecord() {
    int id;
    cout << "Enter Incident ID to delete: ";
    if (!readInt(id)) {
        cout << "Invalid input!\n";
        return;
    }

    if (deleteIncidentHash(id)) {
        saveAllData();
        cout << "Incident record deleted and file updated!\n";
    } else {
        cout << "Incident ID not found!\n";
    }
}

void processEmergency() {
    if (heapSize == 0) {
        cout << "No pending emergencies!\n";
        return;
    }
    if (vehicleQueueCount == 0) {
        cout << "No available emergency vehicles!\n";
        return;
    }

    Incident x;
    removePriority(x);

    int record = searchIncidentHash(x.id);
    if (record == -1) {
        cout << "Skipped deleted incident ID " << x.id << ".\n";
        return;
    }

    string preferred = getPreferredVehicleType(x.priority);
    int vehicleID;
    bool exactMatch = false;
    dequeueMatchingVehicle(preferred, vehicleID, exactMatch);

    int vehicleIndex = searchVehicle(vehicleID);
    if (vehicleIndex == -1) {
        cout << "Vehicle record not found!\n";
        return;
    }

    int path[LOCATIONS + 1];
    int pathLength, distance;
    int start = vehicles[vehicleIndex].location;

    if (!dijkstra(start, x.location, path, pathLength, distance)) {
        cout << "No available route! Incident returned to queue.\n";
        insertPriority(x);
        enqueueVehicle(vehicleID);
        return;
    }

    vehicles[vehicleIndex].available = false;
    incidents[record].status = "Assigned";
    incidents[record].vehicleID = vehicleID;
    saveAllData();

    cout << "\n===== EMERGENCY ASSIGNMENT =====\n";
    cout << "Incident ID: " << x.id << '\n';
    cout << "Emergency: " << x.type << '\n';
    cout << "Priority: " << x.priority << '\n';
    cout << "Assigned Vehicle: " << vehicleID << " (" << vehicles[vehicleIndex].type
         << (exactMatch ? " - Matched" : " - Fallback Unit")
         << ", from L" << start << ")\n";
    cout << "Shortest Route: ";
    for (int i = 0; i < pathLength; i++) {
        cout << "L" << path[i];
        if (i < pathLength - 1) cout << " -> ";
    }
    cout << "\nEstimated Distance: " << distance << " km\n";
}

void completeResponse() {
    int id;
    cout << "Enter completed Incident ID: ";
    if (!readInt(id)) {
        cout << "Invalid input!\n";
        return;
    }

    int record = searchIncidentHash(id);
    if (record == -1 || incidents[record].status != "Assigned") {
        cout << "No assigned incident found!\n";
        return;
    }

    int vehicleIndex = searchVehicle(incidents[record].vehicleID);
    if (vehicleIndex == -1) {
        cout << "Vehicle record not found!\n";
        return;
    }

    int path[LOCATIONS + 1];
    int pathLength, distance;
    int start = vehicles[vehicleIndex].location;
    int destination = incidents[record].location;

    if (!dijkstra(start, destination, path, pathLength, distance)) {
        cout << "Route is currently unavailable. Response cannot be completed yet.\n";
        return;
    }

    vehicles[vehicleIndex].location = destination;
    vehicles[vehicleIndex].available = true;
    incidents[record].status = "Completed";

    addHistoryNode(id, vehicles[vehicleIndex].id, distance);
    enqueueVehicle(vehicles[vehicleIndex].id);
    saveAllData();

    cout << "Response completed and saved to history.txt!\n";
    cout << "Vehicle is available again at L" << destination << ".\n";
}

// =====================================================
// 12. MERGE SORT + LINEAR & BINARY SEARCH
// =====================================================

void mergeArrays(int arr[], int temp[], int left, int mid, int right) {
    int i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        if (arr[i] <= arr[j]) temp[k++] = arr[i++];
        else temp[k++] = arr[j++];
    }
    while (i <= mid) temp[k++] = arr[i++];
    while (j <= right) temp[k++] = arr[j++];
    for (int x = left; x <= right; x++) arr[x] = temp[x];
}

void mergeSort(int arr[], int temp[], int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSort(arr, temp, left, mid);
    mergeSort(arr, temp, mid + 1, right);
    mergeArrays(arr, temp, left, mid, right);
}

int linearSearchArray(int arr[], int n, int target, int &comparisons) {
    comparisons = 0;
    for (int i = 0; i < n; i++) {
        comparisons++;
        if (arr[i] == target)
            return i;
    }
    return -1;
}

int binarySearchArray(int arr[], int n, int target, int &comparisons) {
    comparisons = 0;
    int low = 0, high = n - 1;

    while (low <= high) {
        comparisons++;
        int mid = low + (high - low) / 2;

        if (arr[mid] == target)
            return mid;
        if (arr[mid] < target)
            low = mid + 1;
        else
            high = mid - 1;
    }
    return -1;
}

void searchIncident() {
    int id;
    cout << "Enter Incident ID: ";
    if (!readInt(id)) { cout << "Invalid input!\n"; return; }

    static int ids[MAX_INCIDENTS], temp[MAX_INCIDENTS];
    int activeCount = 0;
    for (int i = 0; i < incidentCount; i++) {
        if (incidents[i].status != "Deleted") {
            ids[activeCount++] = incidents[i].id;
        }
    }

    int linComp = 0, binComp = 0;
    int linear = linearSearchArray(ids, activeCount, id, linComp);

    if (activeCount > 1)
        mergeSort(ids, temp, 0, activeCount - 1);
    int binary = binarySearchArray(ids, activeCount, id, binComp);

    cout << "Linear Search: " << (linear != -1 ? "Found" : "Not Found")
         << " (" << linComp << " comparisons)\n";
    cout << "Binary Search: " << (binary != -1 ? "Found" : "Not Found")
         << " (" << binComp << " comparisons)\n";

    if (linear != -1) {
        int index = searchIncidentHash(id);
        cout << "Emergency: " << incidents[index].type << '\n';
        cout << "Priority: " << incidents[index].priority << '\n';
        cout << "Status: " << incidents[index].status << '\n';
    }
}

void searchVehicle() {
    int id;
    cout << "Enter Vehicle ID: ";
    if (!readInt(id)) { cout << "Invalid input!\n"; return; }

    int ids[MAX_VEHICLES], temp[MAX_VEHICLES];
    for (int i = 0; i < vehicleCount; i++)
        ids[i] = vehicles[i].id;

    int linComp = 0, binComp = 0;
    int linear = linearSearchArray(ids, vehicleCount, id, linComp);

    if (vehicleCount > 1)
        mergeSort(ids, temp, 0, vehicleCount - 1);
    int binary = binarySearchArray(ids, vehicleCount, id, binComp);

    cout << "Linear Search: " << (linear != -1 ? "Found" : "Not Found")
         << " (" << linComp << " comparisons)\n";
    cout << "Binary Search: " << (binary != -1 ? "Found" : "Not Found")
         << " (" << binComp << " comparisons)\n";
}

void searchLocation() {
    int id;
    cout << "Enter Location ID: ";
    if (!readInt(id)) { cout << "Invalid input!\n"; return; }

    int ids[LOCATIONS];
    for (int i = 0; i < LOCATIONS; i++)
        ids[i] = i + 1;

    int linComp = 0, binComp = 0;
    int linear = linearSearchArray(ids, LOCATIONS, id, linComp);
    int binary = binarySearchArray(ids, LOCATIONS, id, binComp);

    cout << "Linear Search: " << (linear != -1 ? "Found" : "Not Found")
         << " (" << linComp << " comparisons)\n";
    cout << "Binary Search: " << (binary != -1 ? "Found" : "Not Found")
         << " (" << binComp << " comparisons)\n";

    if (binary != -1)
        cout << "Location: " << locationNames[id] << '\n';
}

void runSearchBenchmark() {
    int sizes[3] = {100, 1000, 10000};
    static int testData[10000];

    cout << "\n===== SEARCH EXPERIMENT BENCHMARK (TABLE 10.2) =====\n";
    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        for (int i = 0; i < n; i++)
            testData[i] = (i + 1) * 10;

        int targets[3] = {10, n * 10, -999};
        string labels[3] = {"Beginning", "End      ", "Missing  "};

        cout << "\nDataset Size: " << n << " records\n";
        for (int t = 0; t < 3; t++) {
            int linComp = 0, binComp = 0;
            linearSearchArray(testData, n, targets[t], linComp);
            binarySearchArray(testData, n, targets[t], binComp);

            cout << "  " << labels[t]
                 << " -> Linear: " << linComp << " comparisons"
                 << " | Binary: " << binComp << " comparisons\n";
        }
    }
    cout << "====================================================\n";
}

// =====================================================
// 13. REPORTS
// =====================================================

void displayIncidents() {
    cout << "\n===== INCIDENT REPORT =====\n";
    bool any = false;
    for (int i = 0; i < incidentCount; i++) {
        if (incidents[i].status == "Deleted") continue;
        any = true;
        cout << "\nIncident ID: " << incidents[i].id;
        cout << "\nType: " << incidents[i].type;
        cout << "\nPriority: " << incidents[i].priority;
        cout << "\nLocation: L" << incidents[i].location;
        cout << "\nStatus: " << incidents[i].status;
        if (incidents[i].vehicleID == -1)
            cout << "\nVehicle: Not assigned\n";
        else
            cout << "\nVehicle: " << incidents[i].vehicleID << '\n';
    }
    if (!any)
        cout << "No active incidents registered.\n";
}

void displayVehicles() {
    cout << "\n===== VEHICLE REPORT =====\n";
    for (int i = 0; i < vehicleCount; i++) {
        cout << "\nVehicle ID: " << vehicles[i].id;
        cout << "\nType: " << vehicles[i].type;
        cout << "\nLocation: L" << vehicles[i].location;
        cout << "\nStatus: " << (vehicles[i].available ? "Available" : "Assigned") << '\n';
    }
}

void displayHistory() {
    cout << "\n===== RESPONSE HISTORY =====\n";
    if (historyHead == -1) {
        cout << "No completed responses yet.\n";
        return;
    }
    int current = historyHead;
    while (current != -1) {
        cout << "Incident: " << history[current].incidentID
             << " | Vehicle: " << history[current].vehicleID
             << " | Distance: " << history[current].distance << " km\n";
        current = history[current].next;
    }
}

void systemSummary() {
    int available = 0;
    for (int i = 0; i < vehicleCount; i++) {
        if (vehicles[i].available) available++;
    }
    int activeIncidents = 0;
    for (int i = 0; i < incidentCount; i++) {
        if (incidents[i].status != "Deleted") activeIncidents++;
    }

    cout << "\n===== SYSTEM SUMMARY =====\n";
    cout << "Total Active Incidents: " << activeIncidents << '\n';
    cout << "Pending Incidents: " << heapSize << '\n';
    cout << "Total Vehicles: " << vehicleCount << '\n';
    cout << "Available Vehicles: " << available << '\n';
    cout << "Completed Responses: " << historyCount << '\n';
}

// =====================================================
// 14. MAIN MENU
// =====================================================

int main() {
    for (int i = 0; i < HASH_SIZE; i++)
        hashTable[i] = SLOT_EMPTY;

    detectDataFolder();
    loadAllData();

    int choice = -1;

    do {
        cout << "\n============================================\n";
        cout << " SMART CITY EMERGENCY RESPONSE SYSTEM\n";
        cout << "============================================\n";
        cout << "1. Register Emergency Incident\n";
        cout << "2. Process Highest-Priority Emergency\n";
        cout << "3. Add Emergency Vehicle\n";
        cout << "4. Display Vehicles\n";
        cout << "5. Complete Emergency Response\n";
        cout << "6. Find Shortest Route\n";
        cout << "7. Change Road Availability\n";
        cout << "8. Display City Locations\n";
        cout << "9. Display Adjacency List\n";
        cout << "10. Display Adjacency Matrix\n";
        cout << "11. Search Incident\n";
        cout << "12. Search Vehicle\n";
        cout << "13. Search Location\n";
        cout << "14. Display Incident Report\n";
        cout << "15. Display Response History\n";
        cout << "16. Display System Summary\n";
        cout << "17. Delete Incident Record\n";
        cout << "18. Run Search Benchmark (100 / 1,000 / 10,000)\n";
        cout << "0. Exit\n";
        cout << "Enter your choice: ";

        if (!readInt(choice)) {
            cout << "Invalid input! Enter a number.\n";
            choice = -1;
            continue;
        }

        switch (choice) {
            case 1: registerIncident(); break;
            case 2: processEmergency(); break;
            case 3: addVehicle(); break;
            case 4: displayVehicles(); break;
            case 5: completeResponse(); break;
            case 6: findRoute(); break;
            case 7: changeRoadStatus(); break;
            case 8: displayLocations(); break;
            case 9: displayAdjacencyList(); break;
            case 10: displayAdjacencyMatrix(); break;
            case 11: searchIncident(); break;
            case 12: searchVehicle(); break;
            case 13: searchLocation(); break;
            case 14: displayIncidents(); break;
            case 15: displayHistory(); break;
            case 16: systemSummary(); break;
            case 17: removeIncidentRecord(); break;
            case 18: runSearchBenchmark(); break;
            case 0:
                saveAllData();
                cout << "All data saved. Thank you for using the system!\n";
                break;
            default:
                cout << "Invalid choice! Try again.\n";
        }

    } while (choice != 0);

    return 0;
}