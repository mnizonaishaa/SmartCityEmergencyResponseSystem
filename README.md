# Smart City Emergency Response System

A console-based C++ application that manages emergency incidents, emergency vehicles, city routes, road availability, and response history. The system prioritizes critical emergencies and assigns the most suitable available vehicle using the city's weighted road network.

## Features

- Register and delete emergency incidents
- Prioritize incidents with a binary min-heap
- Identify incidents efficiently with a hash table
- Assign vehicles by emergency type and availability
- Dispatch ambulances, fire trucks, police cars, and rescue vans
- Find shortest routes with Dijkstra's algorithm
- Open or close roads and update route calculations
- Search incidents, vehicles, and locations with linear and binary search
- Sort incident data using merge sort
- Compare search performance with benchmark datasets
- Persist incidents, vehicles, roads, locations, and response history

## Emergency Priorities

| Priority | Emergency Type | Preferred Vehicle |
| --- | --- | --- |
| 1 | Life-Threatening Medical Emergency | Ambulance |
| 2 | Fire Emergency | Fire Truck |
| 3 | Major Traffic Accident | Police Car |
| 4 | Infrastructure Failure | Rescue Van |
| 5 | General Complaint | Any available vehicle |

## Requirements

- A C++ compiler with C++11 or newer support (C++17 recommended)
- A terminal or command prompt

## Build and Run

### Linux or macOS

```bash
g++ -std=c++17 main.cpp -o smart-city
./smart-city
```

### Windows (MinGW)

```bash
g++ -std=c++17 main.cpp -o smart-city.exe
smart-city.exe
```

The program displays a numbered menu. Press `0` to save all data and exit.

## Main Menu

1. Register an emergency incident
2. Process the highest-priority emergency
3. Add an emergency vehicle
4. Display all vehicles
5. Complete an emergency response
6. Find the shortest route
7. Change road availability
8. Display city locations
9. Display the adjacency list
10. Display the adjacency matrix
11. Search for an incident
12. Search for a vehicle
13. Search for a location
14. Display incident records
15. Display response history
16. Display system summary
17. Delete an incident record
18. Run the search benchmark

## Data Storage

The application automatically creates or loads the following text files:

| File | Purpose |
| --- | --- |
| `locations.txt` | City locations |
| `roads.txt` | Road connections, distances, and availability |
| `vehicles.txt` | Vehicle records and current status |
| `incidents.txt` | Incident records |
| `history.txt` | Completed emergency responses |

The program checks `../Data/` and `Data/` before using the current directory for data storage. On exit, or after a registration, assignment, or completion, the data is saved automatically.

## Core Data Structures and Algorithms

- **Hash table:** Incident lookup using linear probing
- **Binary min-heap:** Highest-priority incident dispatch
- **Queue:** Available emergency vehicle management
- **Adjacency list and matrix:** City road representation
- **Dijkstra's algorithm:** Shortest weighted route calculation
- **Linked-list structure:** Response history storage
- **Linear and binary search:** Incident, vehicle, and location lookup
- **Merge sort:** Benchmark sorting operations

## Project Structure

```text
.
├── main.cpp
└── README.md
```
