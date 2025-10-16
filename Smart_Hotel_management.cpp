#include <iostream>
#include <vector>
#include <string>
#include <fstream>
using namespace std;

// ---------------- Guest Classes ----------------
class Guest {
protected:
    string name;
    int id;
public:
    Guest(string n, int i) : name(n), id(i) {}
    virtual int getPriority() = 0;  // Determines priority level
    virtual string getType() = 0;   // Returns type (Regular/VIP/Emergency)
    string getName() { return name; }
    int getId() { return id; }
    virtual ~Guest() {}
};

class RegularGuest : public Guest {
public:
    RegularGuest(string n, int i) : Guest(n,i) {}
    int getPriority() override { return 1; }
    string getType() override { return "Regular"; }
};

class VIPGuest : public Guest {
public:
    VIPGuest(string n, int i) : Guest(n,i) {}
    int getPriority() override { return 2; }
    string getType() override { return "VIP"; }
};

class EmergencyGuest : public Guest {
public:
    EmergencyGuest(string n, int i) : Guest(n,i) {}
    int getPriority() override { return 3; }
    string getType() override { return "Emergency"; }
};

// ---------------- Room Class ----------------
class Room {
    int roomId;
    bool occupied;
    Guest* occupant;
public:
    Room(int id) : roomId(id), occupied(false), occupant(nullptr) {}
    bool available() { return !occupied; }
    void allocate(Guest* g) { occupant = g; occupied = true; }
    void vacate() { occupant = nullptr; occupied = false; }
    Guest* getOccupant() { return occupant; }
    int getRoomId() { return roomId; }
};

// ---------------- BookingManager Class ----------------
class BookingManager {
    vector<Room> rooms;
    vector<Guest*> waitingList;
    int guestCounter;

public:
    BookingManager(int totalRooms) : guestCounter(1) {
        for(int i=1;i<=totalRooms;i++)
            rooms.push_back(Room(i));
    }

    // Logging
    void logAction(string action, Guest* g, int roomId) {
        ofstream logFile("log.csv", ios::app);
        logFile << action << "," << g->getName() << "," << g->getType() << "," << roomId << endl;
        logFile.close();
    }

    // Create Booking
    void addBooking(string name, string type) {
        Guest* g;
        if(type == "Regular") g = new RegularGuest(name, guestCounter++);
        else if(type == "VIP") g = new VIPGuest(name, guestCounter++);
        else g = new EmergencyGuest(name, guestCounter++);

        bool allocated = false;

        // Emergency allocation first
        if(type == "Emergency") {
            for(auto &r : rooms) {
                if(r.available()) {
                    r.allocate(g);
                    cout << "Emergency guest " << name << " allocated to Room " << r.getRoomId() << endl;
                    logAction("Check-in", g, r.getRoomId());
                    allocated = true;
                    break;
                }
            }
        }

        // Normal allocation
        if(!allocated) {
            for(auto &r : rooms) {
                if(r.available()) {
                    r.allocate(g);
                    cout << "Guest " << name << " allocated to Room " << r.getRoomId() << endl;
                    logAction("Check-in", g, r.getRoomId());
                    allocated = true;
                    break;
                }
            }
        }

        // Add to waiting list if no rooms
        if(!allocated) {
            waitingList.push_back(g);
            cout << "All rooms occupied. Guest " << name << " added to waiting list." << endl;
        }
    }

    // Read Status
    void displayStatus() {
        cout << "\nRoom Status:\n";
        for(auto &r : rooms) {
            if(r.available()) cout << "Room " << r.getRoomId() << ": Empty\n";
            else cout << "Room " << r.getRoomId() << ": " << r.getOccupant()->getName()
                      << " (" << r.getOccupant()->getType() << ")\n";
        }
        cout << "Waiting List: ";
        if(waitingList.empty()) cout << "None\n";
        else {
            for(auto &g : waitingList)
                cout << g->getName() << "(" << g->getType() << ") ";
            cout << endl;
        }
    }

    // Update Booking
    void updateBooking(int roomId, string newType) {
        for(auto &r : rooms) {
            if(r.getRoomId() == roomId && !r.available()) {
                Guest* oldGuest = r.getOccupant();
                string name = oldGuest->getName();
                int id = oldGuest->getId();
                delete oldGuest;

                Guest* g;
                if(newType == "Regular") g = new RegularGuest(name, id);
                else if(newType == "VIP") g = new VIPGuest(name, id);
                else g = new EmergencyGuest(name, id);

                r.allocate(g);
                cout << "Booking updated: " << name
                     << " is now " << g->getType()
                     << " in Room " << roomId << endl;
                logAction("Update", g, roomId);
                return;
            }
        }
        cout << "Room not found or empty!" << endl;
    }

    // Delete Booking
    void checkOut(int roomId) {
        for(auto &r : rooms) {
            if(r.getRoomId() == roomId && !r.available()) {
                cout << "Guest " << r.getOccupant()->getName() << " checked out from Room " << roomId << endl;
                logAction("Check-out", r.getOccupant(), roomId);
                delete r.getOccupant();
                r.vacate();

                // Allocate from waiting list
                if(!waitingList.empty()) {
                    Guest* nextGuest = waitingList.front();
                    waitingList.erase(waitingList.begin());
                    r.allocate(nextGuest);
                    cout << "Waiting guest " << nextGuest->getName() << " allocated to Room " << roomId << endl;
                    logAction("Check-in", nextGuest, roomId);
                }
                return;
            }
        }
        cout << "Room " << roomId << " is already empty or invalid!" << endl;
    }

    // Destructor
    ~BookingManager() {
        for(auto &r : rooms) {
            if(!r.available()) delete r.getOccupant();
        }
        for(auto &g : waitingList) delete g;
    }
};

// ---------------- Controller / Main ----------------
int main() {
    BookingManager manager(5); // Example: 5 rooms
    int choice;
    string name, type;
    int roomId;

    while(true) {
        cout << "\n--- Smart Hotel Management System ---\n";
        cout << "1. Add Booking\n2. Check-out\n3. Display Status\n4. Update Booking\n5. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        switch(choice) {
            case 1:
                cout << "Enter Guest Name: ";
                cin.ignore();
                getline(cin, name);
                cout << "Enter Type (Regular/VIP/Emergency): ";
                cin >> type;
                manager.addBooking(name, type);
                break;
            case 2:
                cout << "Enter Room ID to Check-out: ";
                cin >> roomId;
                manager.checkOut(roomId);
                break;
            case 3:
                manager.displayStatus();
                break;
            case 4:
                cout << "Enter Room ID to Update: ";
                cin >> roomId;
                cout << "Enter New Type (Regular/VIP/Emergency): ";
                cin >> type;
                manager.updateBooking(roomId, type);
                break;
            case 5:
                cout << "Exiting...\n";
                return 0;
            default:
                cout << "Invalid Choice! Try again.\n";
        }
    }
    return 0;
}

