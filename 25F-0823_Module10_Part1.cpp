#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
using namespace std;

const int HASH_SIZE = 101;
const int HEAP_SIZE = 300;
const int MAX_V = 20;

// ============================================================
//  SMALL HELPER FUNCTIONS
// ============================================================
string toLower(string s) {
    for (int i = 0; i < (int)s.size(); i++)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = s[i] + 32;
    return s;
}

string toUpper(string s) {
    for (int i = 0; i < (int)s.size(); i++)
        if (s[i] >= 'a' && s[i] <= 'z') s[i] = s[i] - 32;
    return s;
}

string trim(const string& s) {
    int a = 0, b = (int)s.size() - 1;
    while (a <= b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b >= a && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) b--;
    return s.substr(a, b - a + 1);
}

bool parseInt(const string& s, int& out) {
    string t = trim(s);
    if (t.empty() || t.size() > 9) return false;
    int i = 0;
    bool negative = false;
    if (t[0] == '-') {
        negative = true;
        i = 1;
        if (t.size() == 1) return false;
    }
    int value = 0;
    for (; i < (int)t.size(); i++) {
        if (t[i] < '0' || t[i] > '9') return false;
        value = value * 10 + (t[i] - '0');
    }
    out = negative ? -value : value;
    return true;
}

string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        cout << "\nInput closed. Goodbye!\n";
        exit(0);
    }
    return trim(s);
}

int splitWords(const string& text, string words[], int maxWords) {
    int n = 0;
    string cur = "";
    for (int i = 0; i <= (int)text.size(); i++) {
        char c = (i < (int)text.size()) ? text[i] : ' ';
        if (c == ' ' || c == '\t' || c == '\r') {
            if (!cur.empty() && n < maxWords) words[n++] = cur;
            cur = "";
        }
        else {
            cur += c;
        }
    }
    return n;
}

string pretty(string s) {
    for (int i = 0; i < (int)s.size(); i++)
        if (s[i] == '_') s[i] = ' ';
    return s;
}

const int BOX_WIDTH = 76;

void borderLine() { cout << "+" << string(BOX_WIDTH, '=') << "+\n"; }

void boxLine(string text) {
    if ((int)text.size() > BOX_WIDTH - 2) text = text.substr(0, BOX_WIDTH - 2);
    cout << "| " << text;
    int pad = BOX_WIDTH - 1 - (int)text.size();
    for (int i = 0; i < pad; i++) cout << ' ';
    cout << "|\n";
}

string priorityName(int p) {
    const char* names[] = { "", "WAR", "HIJACK", "CYBER", "MISSING", "FUEL",
                           "MEDICAL", "WEATHER", "MECHANICAL", "NORMAL" };
    if (p < 1 || p > 9) return "UNKNOWN";
    return names[p];
}

int windowFor(int p) {
    int w[] = { 0, 2, 3, 3, 9, 5, 4, 4, 5, 8 };
    if (p < 1 || p > 9) return 5;
    return w[p];
}

// ============================================================
//  MODULE 10 (PART 1): Engine Setup, Loaders & Tick Simulation
// ============================================================
struct Event { int tick; string kind, name, type, airline, sector, runway; int fuel, pax; };
struct CyberAlert { string group; int sector; int startTick; bool active; int stage; int cutA, cutB, cutW; };
struct MissingFlight { string name; int lastSector; int window; int threshold; int spawnTick; bool active; };

class GameEngine {
public:
    Registration reg;
    HashTable table;
    EmergencyLanding landing;
    CommandHistory history;
    BSTflight bst;
    AVLflight avl;
    SpaceGraph graph;
    RadarSweep radar;
    RouteFinder router;
    RadarMST mst;
    LeaderBoard board;

    Event events[100];
    int eventCount;
    CyberAlert cyber[20];
    int cyberCount;
    MissingFlight missing[20];
    int missingCount;
    string menuLines[40];
    int menuCount;

    string croName;
    int tick, actionsLeft, credibility;
    int maxTicks, startCred, maxCred;
    int flightsLanded, emergenciesResolved, crashes, hijacks, breaches, missingFound, warCountered;
    int testCounter;
    bool gameOver, towerDegraded, fullScreen;
    string result, failCause;

    GameEngine() : radar(&graph), router(&graph), mst(&graph) {
        eventCount = cyberCount = missingCount = menuCount = 0;
        tick = 1; actionsLeft = 2;
        maxTicks = 30; startCred = 100; maxCred = 200;
        credibility = 100;
        flightsLanded = emergenciesResolved = crashes = hijacks = breaches = 0;
        missingFound = warCountered = testCounter = 0;
        gameOver = false; towerDegraded = false; fullScreen = true;
        result = "LOSE"; failCause = "";
    }

    // ---------------- loading files ----------------
    void loadRules(const string& filename) {
        ifstream in(filename.c_str());
        if (!in.is_open()) { cout << "rules.txt missing - using default rules.\n"; return; }
        string line;
        while (getline(in, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;
            size_t eq = line.find('=');
            if (eq == string::npos) continue;
            string key = trim(line.substr(0, eq));
            if (key.find(' ') != string::npos) continue;
            int value;
            if (!parseInt(line.substr(eq + 1), value) || value <= 0) {
                cout << "rules.txt: bad value for " << key << " - using default.\n";
                continue;
            }
            if (key == "maxTicks") maxTicks = value;
            else if (key == "startCredibility") startCred = value;
            else if (key == "maxCredibility") maxCred = value;
        }
        if (maxCred < startCred) maxCred = startCred;
        credibility = startCred;
    }

    bool loadAirspace(const string& filename) {
        ifstream in(filename.c_str());
        if (!in.is_open()) { cout << "Cannot open " << filename << "\n"; return false; }
        string line, w[5];
        while (getline(in, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;
            int n = splitWords(line, w, 5);
            int weight;
            if (n < 3 || !parseInt(w[2], weight) || weight <= 0) { cout << "airspace.txt: skipped bad line: " << line << "\n"; continue; }
            graph.addCorridor(w[0], w[1], weight);
        }
        return graph.getSectorCount() > 0;
    }

    void loadCrew(const string& filename) {
        ifstream in(filename.c_str());
        if (!in.is_open()) { cout << "crew.txt missing - no crew loaded.\n"; return; }
        string line, w[6];
        while (getline(in, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;
            int n = splitWords(line, w, 6);
            if (n < 4) { cout << "crew.txt: skipped bad line: " << line << "\n"; continue; }
            reg.addCrew(w[0], w[1], w[2], w[3]);
        }
    }

    void loadFlights(const string& filename) {
        ifstream in(filename.c_str());
        if (!in.is_open()) { cout << "flights.txt missing - no starting flights.\n"; return; }
        string line, w[12];
        while (getline(in, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;
            int n = splitWords(line, w, 12);
            int pax, fuel, pr, arr;
            if (n < 11 || !parseInt(w[5], pax) || !parseInt(w[6], fuel) ||
                !parseInt(w[9], pr) || !parseInt(w[10], arr) ||
                pr < 1 || pr > 9 || graph.findSector(w[7]) < 0 || graph.findRunway(w[8]) < 0) {
                cout << "flights.txt: skipped bad line: " << line << "\n";
                continue;
            }
            Flight* f = makeFlight(w[0], w[1], w[2], w[3], w[4], pax, fuel,
                graph.names[graph.findSector(w[7])],
                graph.names[graph.findRunway(w[8])], pr);
            f->arrivalTick = arr;
            registerFlight(f);
        }
    }

    void loadScenario(const string& filename) {
        ifstream in(filename.c_str());
        if (!in.is_open()) { cout << "scenario.txt missing - no events will spawn.\n"; return; }
        string line, w[10];
        while (getline(in, line) && eventCount < 100) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;
            int n = splitWords(line, w, 10);
            Event e;
            if (n < 9 || !parseInt(w[0], e.tick) || !parseInt(w[7], e.fuel) || !parseInt(w[8], e.pax)) {
                cout << "scenario.txt: skipped bad line: " << line << "\n";
                continue;
            }
            e.kind = toUpper(w[1]); e.name = w[2]; e.type = w[3]; e.airline = w[4];
            e.sector = w[5]; e.runway = w[6];
            events[eventCount++] = e;
        }
    }

    void loadMenu(const string& filename) {
        ifstream in(filename.c_str());
        string line;
        if (in.is_open())
            while (getline(in, line) && menuCount < 40) menuLines[menuCount++] = line;
        if (menuCount == 0) menuLines[menuCount++] = "(gamemenu.txt missing) choose options 1 to 24";
    }

    // ---------------- creating & syncing flights ----------------
    Flight* makeFlight(const string& call, const string& type, const string& airline,
        const string& from, const string& to, int pax, int fuel,
        const string& sector, const string& runway, int priority) {
        Flight* f = new Flight;
        f->callsign = call; f->aircraftType = type; f->airline = airline;
        f->origin = from; f->destination = to;
        f->passengerCount = pax; f->fuelRemaining = fuel;
        f->currentSector = sector; f->assignedRunway = runway;
        f->priorityLevel = priority; f->arrivalTick = tick;
        f->deadline = tick + windowFor(priority);
        if (priority == 2) {
            const char* names[3] = { "Dart Jet (Political motive)", "Overflow Jet (Criminal motive)", "Dangling Jet (Unknown motive)" };
            int win[3] = { 2, 3, 2 };
            int k = rand() % 3;
            f->threat = names[k];
            f->deadline = tick + win[k];
        }
        else if (priority == 1) {
            f->threat = "NullAir hostile aircraft";
        }
        return f;
    }

    bool registerFlight(Flight* f) {
        if (table.find(f->callsign) != nullptr) {
            cout << "  Flight " << f->callsign << " already exists.\n";
            delete f;
            return false;
        }
        if (!table.insert(f->callsign, f)) {
            cout << "  Hash table is full.\n";
            delete f;
            return false;
        }
        reg.addFlight(f);
        bst.insert(f);
        avl.insert(f);
        landing.addFlight(f);
        return true;
    }

    void removeFromAll(Flight* f) {
        reg.removeFlight(f);
        table.remove(f->callsign);
        bst.remove(f->callsign);
        avl.remove(f->callsign);
    }

    // ---------------- credibility & alerts ----------------
    void lose(const string& cause) {
        if (gameOver) return;
        gameOver = true;
        result = "LOSE";
        failCause = cause;
    }

    void addCred(int amount) {
        credibility += amount;
        if (credibility > maxCred) credibility = maxCred;
        if (credibility < 0) credibility = 0;
        cout << "  Credibility " << (amount >= 0 ? "+" : "") << amount << " -> " << credibility << "\n";
        if (credibility <= 0) lose("Credibility reached zero");
    }

    void wrongCommand(const string& message) {
        int penalty = towerDegraded ? 10 : 5;
        cout << "  [WRONG COMMAND] " << message << "\n";
        addCred(-penalty);
    }

    string randomSector() {
        const char* s[5] = { "AirSegment", "SyntaxSector", "CacheFly", "AlphaTree", "ControlTower" };
        return s[rand() % 5];
    }

    string randomRunway() {
        const char* r[4] = { "Runway12", "Runway04", "Runway17", "Runway09" };
        return r[rand() % 4];
    }

    void addCyberAlert(const string& group, int sector) {
        if (cyberCount >= 20) return;
        CyberAlert& a = cyber[cyberCount++];
        a.group = group; a.sector = sector; a.startTick = tick;
        a.active = true; a.stage = 0; a.cutA = a.cutB = -1; a.cutW = 0;
        borderLine();
        boxLine("*** CYBER ALERT ***");
        boxLine("Radar Relay (" + graph.names[sector] + ") reports");
        boxLine("intrusion by " + group + ".");
        boxLine("");
        boxLine("PRIORITY: CYBER (Level 3)");
        boxLine("WINDOW:   2 ticks");
        boxLine("If not countered: 1 corridor disabled.");
        borderLine();
    }

    void addMissingFlight(const string& name, int sector, int window, int threshold) {
        if (missingCount >= 20) return;
        MissingFlight& m = missing[missingCount++];
        m.name = name; m.lastSector = sector; m.window = window;
        m.threshold = threshold; m.spawnTick = tick; m.active = true;
        borderLine();
        boxLine("*** MISSING FLIGHT ***");
        boxLine(name + " lost radar contact over " + graph.names[sector] + ".");
        boxLine("Last known position recorded.");
        boxLine("");
        boxLine("BFS search window: " + to_string(window) + " ticks.");
        boxLine("Credibility threshold: " + to_string(threshold) + "  (current: " + to_string(credibility) + ")");
        borderLine();
    }

    void recomputeTower() {
        towerDegraded = false;
        for (int i = 0; i < cyberCount; i++)
            if (cyber[i].active && cyber[i].stage >= 2) towerDegraded = true;
    }

    int kindToPriority(const string& k) {
        if (k == "NORMAL") return 9;
        if (k == "FUEL") return 5;
        if (k == "MEDICAL") return 6;
        if (k == "WEATHER") return 7;
        if (k == "MECH") return 8;
        if (k == "HIJACK") return 2;
        if (k == "WAR") return 1;
        return 0;
    }

    void announceFlight(Flight* f) {
        int p = f->priorityLevel;
        string win = to_string(f->deadline - tick) + " ticks";
        if (p == 9) {
            cout << "\n  New arrival: " << f->callsign << " (" << f->aircraftType << ") in "
                << f->currentSector << " -> " << f->assignedRunway << "\n";
            return;
        }
        borderLine();
        if (p == 2) {
            boxLine("*** MAYDAY MAYDAY MAYDAY ***");
            boxLine(f->callsign + ": \"Mayday, Mayday, Mayday, this is " + f->callsign + ",");
            boxLine("         suspected hijack, squawking 7500.\"");
            boxLine("THREAT:   " + f->threat);
        }
        else if (p == 1) {
            int same = 0;
            for (Flight* o = reg.head; o; o = o->next)
                if (o->priorityLevel == 1 && o->currentSector == f->currentSector) same++;
            if (same > 1) boxLine("*** CHECK SIX - WAR EVENT - FURBALL ***");
            else boxLine("*** CHECK SIX - WAR EVENT ***");
            boxLine(f->callsign + ": \"Check six, bandit on your tail.\"");
            boxLine("THREAT:   " + f->threat + " - " + f->callsign);
            boxLine("LOCATION: " + f->currentSector);
        }
        else if (p == 8) {
            boxLine("*** MAYDAY MAYDAY MAYDAY ***");
            boxLine(f->callsign + ": engine / system failure, request landing!");
        }
        else {
            boxLine("*** PAN-PAN PAN-PAN PAN-PAN ***");
            if (p == 5) boxLine(f->callsign + ": \"Bingo fuel, requesting immediate landing.\"");
            if (p == 6) boxLine(f->callsign + ": \"Onboard medical emergency, request landing.\"");
            if (p == 7) boxLine(f->callsign + ": \"Weather diversion needed, request new runway.\"");
        }
        boxLine("PRIORITY: " + priorityName(p) + " (Level " + to_string(p) + ")");
        boxLine("WINDOW:   " + win);
        borderLine();
    }

    void spawnEvent(const Event& e) {
        string sectorName = e.sector;
        if (toLower(sectorName) == "random") sectorName = randomSector();
        int sec = graph.findSector(sectorName);
        if (sec < 0) return;
        if (e.kind == "CYBER") { addCyberAlert(e.name, sec); return; }
        if (e.kind == "MISSING") { addMissingFlight(e.name, sec, e.fuel, e.pax); return; }
        int p = kindToPriority(e.kind);
        if (p == 0) return;
        string rw = e.runway;
        if (toLower(rw) == "random") rw = randomRunway();
        int r = graph.findRunway(rw);
        if (r < 0) return;
        Flight* f = makeFlight(e.name, e.type, e.airline, "Unknown", "Faisalabad",
            e.pax, e.fuel, graph.names[sec], graph.names[r], p);
        if (registerFlight(f)) announceFlight(f);
    }

    void spawnEventsForTick() {
        for (int i = 0; i < eventCount; i++)
            if (events[i].tick == tick) spawnEvent(events[i]);
    }

    // ---------------- landing / crash / tick simulation ----------------
    void landFlight(Flight* f) {
        cout << "  " << f->callsign << " reached " << f->assignedRunway << ". LANDED.\n";
        cout << "  " << f->callsign << " landed safely.\n";
        addCred(2);
        flightsLanded++;
        if (f->priorityLevel >= 5 && f->priorityLevel <= 8) {
            emergenciesResolved++;
            if (f->assignedRunway == "Runway04" || f->assignedRunway == "Runway17") {
                cout << "  Emergency landed on a non-emergency runway!\n";
                addCred(-10);
            }
        }
        f->status = 2;
        removeFromAll(f);
    }

    void crashFlight(Flight* f) {
        cout << "  *** SQUAWK 7700 *** " << f->callsign << " has CRASHED!\n";
        crashes++;
        addCred(-50);
        f->status = 3;
        removeFromAll(f);
        lose("Crash of flight " + f->callsign);
    }

    void escalateFlight(Flight* f) {
        switch (f->priorityLevel) {
        case 1:
            cout << "  *** " << f->callsign << " (hostile) was not handled in time! ***\n";
            lose("War failure - hostile aircraft " + f->callsign + " not handled");
            break;
        case 2:
            cout << "  *** " << f->callsign << " was hijacked and vanished! ***\n";
            hijacks++;
            lose("Hijack of " + f->callsign + " succeeded");
            break;
        case 5: case 7: case 8:
            cout << "  " << f->callsign << " ran out of time (" << priorityName(f->priorityLevel) << ").\n";
            crashFlight(f);
            break;
        case 6:
            cout << "  " << f->callsign << ": passenger casualty! (medical emergency not landed in time)\n";
            addCred(-20);
            f->status = 3;
            removeFromAll(f);
            break;
        case 9:
            cout << "  " << f->callsign << " waited too long and now reports LOW FUEL (Pan-Pan)!\n";
            f->priorityLevel = 5;
            f->deadline = tick + windowFor(5);
            landing.addFlight(f);
            break;
        }
    }

    void simulate() {
        cout << "\n--- Simulation advance ---\n";
        tick++;
        reg.updateAllFlights();

        Flight* f = reg.head;
        while (f && !gameOver) {
            Flight* nxt = f->next;
            if (f->status == 4) {
                removeFromAll(f);
            }
            else if (f->status == 1) {
                f->travelLeft--;
                if (f->travelLeft <= 0) landFlight(f);
                else if (f->fuelRemaining <= 0) crashFlight(f);
                else cout << "  " << f->callsign << " en route to " << f->assignedRunway
                    << " (" << f->travelLeft << " tick(s) left, fuel " << f->fuelRemaining << ")\n";
            }
            else if (f->status == 0) {
                if (f->fuelRemaining <= 0) crashFlight(f);
                else if (f->fuelRemaining <= 3 && f->priorityLevel >= 3)
                    cout << "  WARNING: " << f->callsign << " fuel is only " << f->fuelRemaining << "!\n";
            }
            f = nxt;
        }

        f = reg.head;
        while (f && !gameOver) {
            Flight* nxt = f->next;
            if (f->status == 0 && tick >= f->deadline) escalateFlight(f);
            f = nxt;
        }

        for (int i = 0; i < missingCount && !gameOver; i++)
            if (missing[i].active && tick >= missing[i].spawnTick + missing[i].window) {
                missing[i].active = false;
                cout << "  *** " << missing[i].name << " breached the RESTRICTED ZONE! Hijack-style alarm! ***\n";
                hijacks++;
                lose("Restricted Zone breach by missing flight " + missing[i].name);
            }

        for (int i = 0; i < cyberCount && !gameOver; i++) {
            CyberAlert& a = cyber[i];
            if (!a.active) continue;
            int age = tick - a.startTick;
            if (age >= 4) {
                cout << "  *** CYBER BREACH: Control Tower disabled by " << a.group << "! ***\n";
                breaches++;
                lose("Cyber breach by " + a.group);
            }
            else if (age >= 3 && a.stage < 2) {
                a.stage = 2;
                towerDegraded = true;
                cout << "  Cyber alert not countered: Control Tower DEGRADED. Routing now costs 2 actions, wrong commands cost double.\n";
            }
            else if (age >= 2 && a.stage < 1) {
                a.stage = 1;
                cutCorridor(a);
                addCred(-15);
            }
        }

        if (!gameOver && tick > maxTicks) {
            gameOver = true;
            result = "WIN";
            return;
        }

        if (!gameOver) spawnEventsForTick();
        actionsLeft = 2;
        fullScreen = true;
    }

    void cutCorridor(CyberAlert& a) {
        EdgeNode* pick = nullptr;
        for (EdgeNode* e = graph.adj[a.sector]; e; e = e->next) {
            if (pick == nullptr) pick = e;
            if (!graph.isRunway(e->to)) { pick = e; break; }
        }
        if (pick == nullptr) { cout << "  Cyber alert: no corridor left to disable.\n"; return; }
        a.cutA = a.sector; a.cutB = pick->to; a.cutW = pick->weight;
        cout << "  Cyber alert not countered: corridor " << graph.names[a.cutA] << " <-> "
            << graph.names[a.cutB] << " DISABLED!\n";
        graph.removeCorridor(a.cutA, a.cutB);
    }

    void endTurn() {
        cout << "[End Turn - advancing to next tick]\n";
        simulate();
    }