// Module 10 (part 2)

string timeString() {
    int seconds = (tick - 1) * 30;
    int m = seconds / 60, s = seconds % 60;
    string a = to_string(m), b = to_string(s);
    if (a.size() < 2) a = "0" + a;
    if (b.size() < 2) b = "0" + b;
    return a + ":" + b;
}
int pendingEmergencies() {
    int n = 0;
    for (Flight* f = reg.head; f; f = f->next)
        if (f->status == 0 && f->priorityLevel < 9) n++;
    for (int i = 0; i < cyberCount; i++) if (cyber[i].active) n++;
    for (int i = 0; i < missingCount; i++) if (missing[i].active) n++;
    return n;
}
void showRadar() {
    boxLine("RADAR");
    if (reg.head == nullptr) boxLine("  (sky is empty)");
    for (Flight* f = reg.head; f; f = f->next) {
        string s = "  [" + f->currentSector + "] " + f->callsign + " " + f->aircraftType +
            " -> " + f->assignedRunway + "  fuel " + to_string(f->fuelRemaining);
        if (f->priorityLevel < 9) s += "  " + priorityName(f->priorityLevel);
        if (f->status == 1) s += "  (cleared)";
        boxLine(s);
    }
    for (int i = 0; i < cyberCount; i++)
        if (cyber[i].active)
            boxLine("  CYBER ALERT at " + graph.names[cyber[i].sector] + " by " + cyber[i].group +
                " (stage " + to_string(cyber[i].stage) + ")");
    for (int i = 0; i < missingCount; i++)
        if (missing[i].active)
            boxLine("  MISSING " + missing[i].name + " last seen " + graph.names[missing[i].lastSector] +
                ", ticks left " + to_string(missing[i].spawnTick + missing[i].window - tick));
}    void showTurnHeader() {
    cout << "\n";
    borderLine();
    boxLine("TICK " + to_string(tick) + " / " + to_string(maxTicks) + "   |   Time: " + timeString() +
        "   |   Actions: " + to_string(actionsLeft) + "/2");
    borderLine();
    boxLine("Credibility: " + to_string(credibility) + (towerDegraded ? "     [CONTROL TOWER DEGRADED]" : ""));
    boxLine("Active Flights: " + to_string(reg.flightCount) + "    Pending Emergencies: " + to_string(pendingEmergencies()));
    borderLine();
    showRadar();
    borderLine();
}
void showMenu() {
    for (int i = 0; i < menuCount; i++) cout << menuLines[i] << "\n";
}
void showPending() {
    cout << "  --- Normal landing queue (FIFO) ---\n";
    landing.normalQ.displayNormalQueue();
    cout << "  --- Emergency heap (highest priority first) ---\n";
    landing.heap.displayHeap();
    for (int i = 0; i < cyberCount; i++)
        if (cyber[i].active) cout << "  Cyber alert at " << graph.names[cyber[i].sector] << " by " << cyber[i].group << "\n";
    for (int i = 0; i < missingCount; i++)
        if (missing[i].active)
            cout << "  Missing flight " << missing[i].name << " (needs credibility " << missing[i].threshold << ")\n";
}
//control tower degrade check
int routingCost() { return towerDegraded ? 2 : 1; }

bool canAct(int cost) {
    if (cost > actionsLeft) {
        cout << "  Not enough actions left this turn (need " << cost << ", have " << actionsLeft
            << "). Use [23] to end the turn.\n";
        return false;
    }
    return true;
}
Flight* askFlight() {
    string c = toUpper(readLine("Callsign: "));
    Flight* f = table.find(c);          // hash table lookup
    if (f == nullptr) wrongCommand("Flight '" + c + "' does not exist.");
    return f;
}
int askRunway() {
    string r = readLine("Runway: ");
    int idx = graph.findRunway(r);
    if (idx < 0) wrongCommand("Runway '" + r + "' does not exist.");
    return idx;
}
int askSector(const string& prompt) {
    string s = readLine(prompt);
    int idx = graph.findSector(s);
    if (idx < 0) wrongCommand("Sector '" + s + "' does not exist.");
    return idx;
}

Snapshot makeSnapshot(Flight* f, int credDelta) {
    Snapshot s;
    s.flight = f; s.runway = f->assignedRunway; s.sector = f->currentSector;
    s.priority = f->priorityLevel; s.status = f->status; s.deadline = f->deadline;
    s.travelLeft = f->travelLeft; s.credDelta = credDelta;
    return s;
}


void clearFlight() {
    int cost = routingCost();
    if (!canAct(cost)) return;
    Flight* f = askFlight();
    if (!f) return;
    if (f->status != 0) { wrongCommand(f->callsign + " is already cleared."); return; }
    if (f->priorityLevel <= 2) { wrongCommand(f->callsign + " is a War/Hijack aircraft. Use Intercept [09]."); return; }
    int r = askRunway();
    if (r < 0) return;
    Route route = router.findFastestRoute(graph.findSector(f->currentSector), r);
    if (route.cost < 0) { wrongCommand(f->callsign + " cannot reach " + graph.names[r] + " (no path)."); return; }
    history.pushSnapshot(makeSnapshot(f, 0));
    f->assignedRunway = graph.names[r];
    cout << "  CRO: \"" << f->callsign << ", cleared for landing " << f->assignedRunway << ".\"\n";
    cout << "  " << f->callsign << ": \"Wilco, cleared " << f->assignedRunway << ", " << f->callsign << ".\"\n";
    startLanding(f, route);
    history.logCommand("CLEAR FOR " + f->assignedRunway, f->callsign, tick);
    actionsLeft -= cost;
}

void rerouteFlight() {
    int cost = routingCost();
    if (!canAct(cost)) return;
    Flight* f = askFlight();
    if (!f) return;
    if (f->status > 1) { wrongCommand(f->callsign + " cannot be rerouted."); return; }
    if (f->priorityLevel <= 2) { wrongCommand(f->callsign + " is a War/Hijack aircraft. Use Intercept [09]."); return; }
    int r = askRunway();
    if (r < 0) return;
    Route route = router.findFastestRoute(graph.findSector(f->currentSector), r);
    if (route.cost < 0) { wrongCommand(f->callsign + " cannot reach " + graph.names[r] + " (no path)."); return; }
    history.pushSnapshot(makeSnapshot(f, 0));
    f->assignedRunway = graph.names[r];
    cout << "  CRO: \"Roger " << f->callsign << ", vector to " << f->assignedRunway << ".\"\n";
    cout << "  " << f->callsign << ": \"Wilco.\"\n";
    router.printRoute(route);
    if (f->status == 1) f->travelLeft = route.cost > 0 ? route.cost : 1;
    if (f->priorityLevel == 7) {            // weather diversion solved
        f->priorityLevel = 9;
        f->deadline = tick + windowFor(9);
        emergenciesResolved++;
        landing.addFlight(f);
        cout << "  Weather diversion solved. " << f->callsign << " returns to normal flow.\n";
    }
    history.logCommand("REROUTE TO " + f->assignedRunway, f->callsign, tick);
    actionsLeft -= cost;
}  
void interceptAircraft() {
    string s = readLine("Callsign (or sector for a group of hostiles): ");
    Flight* f = table.find(toUpper(s));
    if (f != nullptr) {
        if (f->status != 0 || f->priorityLevel > 2) { wrongCommand(f->callsign + " is not a War/Hijack threat."); return; }
        if (f->priorityLevel == 2) {
            history.pushSnapshot(makeSnapshot(f, 20));
            cout << "  Intercept team dispatched. HIJACK countered.\n";
            f->priorityLevel = 9;
            f->deadline = tick + windowFor(9);
            f->threat = "";
            landing.addFlight(f);
            emergenciesResolved++;
            addCred(20);
        }
        else {
            history.pushSnapshot(makeSnapshot(f, 30));
            cout << "  CRO: \"Bandit confirmed. " << f->callsign << ", interceptors engaged.\"\n";
            cout << "  " << f->callsign << ": \"Tally, breaking off.\"\n";
            f->status = 4;
            warCountered++;
            emergenciesResolved++;
            addCred(30);
        }
        history.logCommand("INTERCEPT", f->callsign, tick);
        actionsLeft--;
        return;
    }
    int sec = graph.findSector(s);
    if (sec < 0) { wrongCommand("'" + s + "' is neither a flight nor a sector."); return; }
    Flight* hostile[10];
    int n = 0;
    for (Flight* o = reg.head; o && n < 10; o = o->next)
        if (o->status == 0 && o->priorityLevel == 1 && o->currentSector == graph.names[sec]) hostile[n++] = o;
    if (n == 0) { wrongCommand("No hostile aircraft in " + graph.names[sec] + "."); return; }
    cout << "  CRO: \"Furball, furball - multiple bandits in " << graph.names[sec] << " sector.\"\n";
    for (int i = 0; i < n; i++) {
        history.pushSnapshot(makeSnapshot(hostile[i], i == n - 1 ? 30 : 0));
        cout << "  " << hostile[i]->callsign << ": \"Tally, breaking off.\"\n";
        hostile[i]->status = 4;
    }
    cout << "  All " << n << " hostile(s) intercepted in one action.\n";
    warCountered++;
    emergenciesResolved++;
    addCred(30);
    history.logCommand("INTERCEPT SECTOR", graph.names[sec], tick);
    actionsLeft--;
}
void escalatePriority() {
    Flight* f = askFlight();
    if (!f) return;
    if (f->status != 0 || f->priorityLevel <= 5) { wrongCommand(f->callsign + " cannot be escalated any further."); return; }
    history.pushSnapshot(makeSnapshot(f, 0));
    f->priorityLevel--;
    int newDeadline = tick + windowFor(f->priorityLevel);
    if (newDeadline < f->deadline) f->deadline = newDeadline;     // escalation shortens the window
    landing.addFlight(f);
    cout << "  " << f->callsign << " escalated to " << priorityName(f->priorityLevel)
        << " (deadline tick " << f->deadline << ").\n";
    history.logCommand("ESCALATE", f->callsign, tick);
    actionsLeft--;
}

void counterCyber() {
    int sec = askSector("Sector: ");
    if (sec < 0) return;
    int found = -1;
    for (int i = 0; i < cyberCount; i++)
        if (cyber[i].active && cyber[i].sector == sec) found = i;
    if (found < 0) { wrongCommand("No active cyber alert in " + graph.names[sec] + "."); return; }
    CyberAlert& a = cyber[found];
    Snapshot s;
    s.cyberIndex = found;
    s.credDelta = 15;
    history.pushSnapshot(s);
    a.active = false;
    if (a.stage >= 1 && a.cutW > 0) graph.addCorridorById(a.cutA, a.cutB, a.cutW);   // repair corridor
    recomputeTower();
    cout << "  CRO: \"Counter-cyber protocol engaged on " << graph.names[sec] << ".\"\n";
    cout << "  Alert resolved.\n";
    emergenciesResolved++;
    addCred(15);
    history.logCommand("COUNTER CYBER", graph.names[sec], tick);
    actionsLeft--;
}

void undoLastCommand() {
    Snapshot s;
    if (!history.undo(s)) { cout << "  Nothing to undo.\n"; return; }
    if (s.cyberIndex >= 0) {
        CyberAlert& a = cyber[s.cyberIndex];
        a.active = true;
        if (a.stage >= 1 && a.cutW > 0) graph.removeCorridor(a.cutA, a.cutB);
        recomputeTower();
        emergenciesResolved--;
        cout << "  Undo: cyber alert at " << graph.names[a.sector] << " is active again.\n";
    }
    else if (s.flight != nullptr && s.flight->inRegistry) {
        Flight* f = s.flight;
        f->assignedRunway = s.runway; f->currentSector = s.sector;
        f->priorityLevel = s.priority; f->status = s.status;
        f->deadline = s.deadline; f->travelLeft = s.travelLeft;
        if (f->status == 0) landing.addFlight(f);
        if (s.credDelta > 0) {
            emergenciesResolved--;
            if (s.priority == 1) warCountered--;
        }
        cout << "  Undo: " << f->callsign << " restored (runway " << f->assignedRunway
            << ", " << priorityName(f->priorityLevel) << ", " << statusText(f) << ").\n";
    }
    else {
        cout << "  Undo: that flight is already gone, nothing to restore.\n";
    }
    if (s.credDelta != 0) addCred(-s.credDelta);
    history.logCommand("UNDO", "", tick);
    actionsLeft--;
}
void bfsSweep() {
    int cost = routingCost();
    if (!canAct(cost)) return;
    int tower = graph.findSector("ControlTower");
    if (tower < 0) { cout << "  Control Tower not found.\n"; return; }
    cout << "  BFS radar sweep from ControlTower:";
    int visited = radar.bfsFrom(tower, true);
    cout << "  Sectors reached: " << visited << " of " << graph.getSectorCount() << "\n";
    cout << "  Within 2 hops of the Control Tower: ";
    for (int i = 0; i < graph.getSectorCount(); i++)
        if (radar.lastLevel[i] >= 0 && radar.lastLevel[i] <= 2) cout << graph.names[i] << "  ";
    cout << "\n";
    history.logCommand("BFS SWEEP", "", tick);
    actionsLeft -= cost;
}

void dfsSweep() {
    int cost = routingCost();
    if (!canAct(cost)) return;
    string s = readLine("Start sector (Enter = ControlTower): ");
    if (s.empty()) s = "ControlTower";
    int src = graph.findSector(s);
    if (src < 0) { wrongCommand("Sector '" + s + "' does not exist."); return; }
    cout << "  DFS from " << graph.names[src] << ":\n";
    radar.dfsFrom(src);
    int alpha = graph.findSector("AlphaTree"), r17 = graph.findSector("Runway17");
    if (alpha >= 0 && r17 >= 0)
        cout << "  Is Runway17 reachable from AlphaTree? " << (radar.isReachable(alpha, r17) ? "YES" : "NO") << "\n";
    int zone = graph.findSector("RestrictedZone");
    for (int i = 0; i < missingCount; i++)
        if (missing[i].active && zone >= 0)
            cout << "  Path from " << graph.names[missing[i].lastSector] << " (last seen " << missing[i].name
            << ") to RestrictedZone? " << (radar.isReachable(missing[i].lastSector, zone) ? "YES" : "NO") << "\n";
    history.logCommand("DFS SWEEP", "", tick);
    actionsLeft -= cost;
}
void searchMissing() {
    string name = toUpper(readLine("Missing flight name: "));
    int found = -1;
    for (int i = 0; i < missingCount; i++)
        if (missing[i].active && toUpper(missing[i].name) == name) found = i;
    if (found < 0) { wrongCommand("No active missing flight called '" + name + "'."); return; }
    MissingFlight& m = missing[found];
    if (credibility < m.threshold) {
        wrongCommand("Credibility " + to_string(credibility) + " is below the required " + to_string(m.threshold) + ".");
        return;
    }
    cout << "  Last known sector: " << graph.names[m.lastSector] << "\n  Running BFS from ControlTower...\n";
    if (radar.searchMissingFlight(m.lastSector)) {
        cout << "  Flight " << m.name << " located in " << graph.names[m.lastSector] << ".\n";
        m.active = false;
        missingFound++;
        emergenciesResolved++;
        addCred(20);
    }
    else {
        cout << "  No path to " << graph.names[m.lastSector] << " right now (corridor disabled?). Not found yet.\n";
    }
    history.logCommand("SEARCH MISSING", m.name, tick);
    actionsLeft--;
}
void minimumCoverage() {
    mst.computeMST();
    mst.displayMST();
    mst.verifyConnectivity();
    history.logCommand("MST", "", tick);
    actionsLeft--;
}
void compareHeights() {
    cout << "  Live trees now -> BST height: " << bst.height() << ", AVL height: " << avl.height() << "\n";
    cout << "  Demo: inserting 15 callsigns in alphabetical order...\n";
    Flight demo[15];
    BSTflight tb;
    AVLflight ta;
    for (int i = 0; i < 15; i++) {
        demo[i].callsign = (i < 9 ? "AA-0" : "AA-") + to_string(i + 1);
        tb.insert(&demo[i]);
        ta.insert(&demo[i]);
    }
    cout << "    BST height: " << tb.height() << "   AVL height: " << ta.height() << "\n";
}

void showFlightRecords() {
    reg.displayAllFlights();
    cout << "  Manifest (BST in-order, alphabetical):\n";
    bst.inorderTraversal();
    table.displayStats();
}

void showAirspace() {
    graph.displayAdjacencyList();
    graph.displayAdjacencyMatrix();
}
    void handleChoice(int c) {
        switch (c) {
        case 1: registerAircraft(); break;
        case 2: registerCrew(); break;
        case 3: searchFlight(); break;
        case 4: addNormalArrival(); break;
        case 5: addEmergencyArrival(); break;
        case 6: processNextLanding(); break;
        case 7: clearFlight(); break;
        case 8: rerouteFlight(); break;
        case 9: interceptAircraft(); break;
        case 10: escalatePriority(); break;
        case 11: counterCyber(); break;
        case 12: undoLastCommand(); break;
        case 13: showPending(); break;
        case 14: reg.displayAllCrew(); break;
        case 15: showFlightRecords(); break;
        case 16: showAirspace(); break;
        case 17: bfsSweep(); break;
        case 18: dfsSweep(); break;
        case 19: searchMissing(); break;
        case 20: findRoute(); break;
        case 21: minimumCoverage(); break;
        case 22: compareHeights(); break;
        case 23: actionsLeft = 0; break;
        case 24:
            cout << "  Leaving the game counts as a LOSE.\n";
            lose("Player exited to main menu");
            break;
        }
    }

    bool startNewGame() {
        cout << "\n";
        croName = "";
        while (croName.empty()) {
            string n = readLine("Enter CRO name: ");
            if (n.empty()) { cout << "Name cannot be empty.\n"; continue; }
            if (n.find(' ') != string::npos) {
                string ch = readLine("Names cannot contain spaces. Use [1] underscore (_) or [2] dot (.) instead? ");
                if (ch != "1" && ch != "2") { cout << "Please type 1 or 2.\n"; continue; }
                char rep = (ch == "1") ? '_' : '.';
                for (int i = 0; i < (int)n.size(); i++) if (n[i] == ' ') n[i] = rep;
            }
            for (int i = 0; i < (int)n.size(); i++) if (n[i] == '|') n[i] = '_';
            croName = n;
        }
        loadRules("rules.txt");
        if (!loadAirspace("airspace.txt")) { cout << "airspace.txt is missing or empty. Cannot start.\n"; return false; }
        loadCrew("crew.txt");
        loadScenario("scenario.txt");
        loadMenu("gamemenu.txt");
        loadFlights("flights.txt");
        spawnEventsForTick();
        cout << "Loading scenario... " << reg.flightCount << " flights active. "
            << maxTicks << " ticks to survive. Starting credibility " << credibility << ".\n";
        return true;
    }

    void play() {
        while (!gameOver) {
            if (fullScreen) {
                showTurnHeader();
                showMenu();
                fullScreen = false;
            }
            string line = readLine("Choice: ");
            int c;
            if (!parseInt(line, c) || c < 1 || c > 24) {
                wrongCommand("Invalid menu choice '" + line + "'. Choose 1 to 24.");
            }
            else {
                handleChoice(c);
            }
            if (!gameOver && actionsLeft <= 0) endTurn();
            else if (!gameOver) cout << "  (actions left this turn: " << actionsLeft << ")\n";
        }
        finishGame();
    }

    void finishGame() {
        int ticksUsed = tick;
        if (ticksUsed > maxTicks) ticksUsed = maxTicks;

        cout << "\n";
        borderLine();
        if (result == "WIN") boxLine("YOU WIN");
        else boxLine("YOU LOSE");
        borderLine();

        cout << "CRO:                   " << croName << endl;
        cout << "Final Credibility:     " << credibility << endl;
        cout << "Ticks Used:            " << ticksUsed << endl;
        cout << "Flights Landed Safely: " << flightsLanded << endl;
        cout << "Emergencies Resolved:  " << emergenciesResolved << endl;
        cout << "Crashes:               " << crashes << endl;
        cout << "Hijacks:               " << hijacks << endl;
        cout << "Cyber Breaches:        " << breaches << endl;
        cout << "Missing Found:         " << missingFound << endl;
        cout << "War Countered:         " << warCountered << endl;

        if (result != "WIN") cout << "Failure cause:         " << failCause << endl;
        borderLine();

        cout << "Last commands:\n";
        history.displayHistory(5);

        board.saveResult(croName, result, credibility, ticksUsed, crashes, hijacks, breaches);
        cout << "Result saved to leaderboard.\n";
    }
};

void mainMenu() {
    cout << "\n";
    borderLine();
    boxLine("                  MAYDAY-404 - MAIN MENU");
    borderLine();
    boxLine("  [1] New Game");
    boxLine("  [2] View Leaderboard");
    boxLine("  [3] About");
    boxLine("  [4] Rules");
    boxLine("  [5] Exit");
    borderLine();
}

int main() {
    srand((unsigned)time(0));
    LeaderBoard board;
    while (true) {
        mainMenu();
        int choice;
        if (!parseInt(readLine("Choice: "), choice)) {
            cout << "Invalid input. Please type a number from 1 to 5.\n";
            continue;
        }
        if (choice == 1) {
            GameEngine game;
            if (game.startNewGame()) game.play();
        }
        else if (choice == 2) board.displayLeaderboard();
        else if (choice == 3) showFile("about.txt");
        else if (choice == 4) showFile("rules.txt");
        else if (choice == 5) { cout << "Thank you for playing MayDay-404!\n"; break; }
        else cout << "Invalid choice. Please type a number from 1 to 5.\n";
    }
    return 0;
}
