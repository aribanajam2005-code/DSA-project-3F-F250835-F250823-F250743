
// menu actions 
void registerAircraft() { // register user 
    string call = toUpper(readLine("Callsign: "));  // convert into uper 
    if (call.empty() || call.find(' ') != string::npos) { // check if call sign is empty
        wrongCommand("Invalid callsign.");
        return;
    }
    if (table.find(call)) {  // callsign register
        wrongCommand("Callsign already registered.");
        return;
    }
    string type = readLine("Aircraft type (no spaces): ");  // take craft type
    string airline = readLine("Airline: ");
    string from = readLine("Origin: ");
    string to = readLine("Destination: ");
    int pax, fuel, pr; // passenger , fuel , priority
    if (!parseInt(readLine("Passenger count: "), pax) || pax < 0) { // valid count
        wrongCommand("Invalid passenger count.");
        return;
    }
    if (!parseInt(readLine("Fuel remaining (ticks): "), fuel) || fuel <= 0) {  // valid fuel
        wrongCommand("Invalid fuel.");
        return;
    }
    string sec = readLine("Current sector: ");
    int si = graph.findSector(sec);  // index of sector in graph
    if (si < 0 || graph.isRunway(si)) {
        wrongCommand("Invalid sector.");
        return;
    }
    int ri = graph.findRunway(readLine("Assigned runway: "));
    if (ri < 0) {   // invalid runaway
        wrongCommand("Invalid runway.");
        return;
    }
    // alow priority
    if (!parseInt(readLine("Priority (1=War 2=Hijack 5=Fuel 6=Medical 7=Weather 8=Mech 9=Normal): "), pr)
        || !(pr == 1 || pr == 2 || (pr >= 5 && pr <= 9))) {
        wrongCommand("Invalid priority."); return;
    }
    if (type.empty()) type = "Unknown";
    if (airline.empty()) airline = "Unknown";
    if (from.empty()) from = "Unknown";
    if (to.empty()) to = "Unknown";
    // create flight obj
    Flight* f = makeFlight(call, type, airline, from, to, pax, fuel, graph.names[si], graph.names[ri], pr);
    if (!registerFlight(f))
        return;
    cout << "  CRO: \"" << call << ", registered. Welcome to BitLand airspace.\"\n";
    announceFlight(f);// anounce newly register flight 
    history.logCommand("REGISTER", call, tick); // save history 
    actionsLeft--;
}
// reg new crew member 
void registerCrew() {
    string id = readLine("Employee ID: ");
    string name = readLine("Name: ");
    string role = readLine("Role (Pilot / Co-Pilot / Cabin-Crew): ");
    string call = toUpper(readLine("Assigned callsign: "));
    if (id.empty() || name.empty() || role.empty() || call.empty()) {
        wrongCommand("Crew fields cannot be empty.");
        return;
    }
    for (int i = 0; i < (int)name.size(); i++)  // for name char 
        if (name[i] == ' ')
            name[i] = '_';  // replace  ' ' to -
    for (int i = 0; i < (int)role.size(); i++)  // role char
        if (role[i] == ' ')
            role[i] = '-';
    reg.addCrew(id, name, role, call);
    cout << "  Crew member " << pretty(name) << " added.\n";
    history.logCommand("REGISTER CREW", call, tick);
    actionsLeft--;
}

void searchFlight() {  // search for reg flight
    string c = toUpper(readLine("Callsign: "));
    Flight* f = table.find(c);
    if (f == nullptr) {
        wrongCommand("Flight '" + c + "' not found.");
        return;
    }
    cout << "  Callsign: " << f->callsign << "   Type: " << f->aircraftType << "   Airline: " << f->airline << "\n";
    cout << "  Route: " << f->origin << " -> " << f->destination << "   Passengers: " << f->passengerCount << "\n";
    cout << "  Sector: " << f->currentSector << "   Runway: " << f->assignedRunway << "   Fuel: " << f->fuelRemaining << "\n";
    cout << "  Priority: " << priorityName(f->priorityLevel) << "   Status: " << statusText(f)
        << "   Pilot: " << reg.pilotOf(f->callsign) << "\n";
    history.logCommand("SEARCH", c, tick);
    actionsLeft--;
}

void addNormalArrival() {  //  testing 
    testCounter++;
    string call = "BB-" + to_string(600 + testCounter);
    string sec = randomSector(), rw = randomRunway();
    Flight* f = makeFlight(call, "ATR-72", "BlackBox", "Unknown", "Faisalabad", 60, 20, sec, rw, 9);
    if (!registerFlight(f))
        return;
    announceFlight(f);  // anounce newly added flight 
    history.logCommand("ADD NORMAL", call, tick);
    actionsLeft--;
}

void addEmergencyArrival() {        //  testing 
    int p;
    if (!parseInt(readLine("Emergency (1=War 2=Hijack 3=Cyber 4=Missing 5=Fuel 6=Medical 7=Weather 8=Mechanical): "), p)
        || p < 1 || p > 8) {
        wrongCommand("Invalid emergency type."); return;
    }
    if (p == 3) {
        const char* g[3] = { "PhantomRoot", "LeakAir", "CrackHeap" };
        //Randomly selects cyber threat and sector adds cyber alert there
        addCyberAlert(g[rand() % 3], graph.findSector(randomSector()));
    }
    else if (p == 4) {
        const char* nm[4] = { "MH370", "PK404", "FT739", "GA542" };
        const char* sc[4] = { "RestrictedZone", "SyntaxSector", "CacheFly", "AirSegment" };
        int win[4] = { 6, 9, 13, 15 }, th[4] = { 63, 54, 40, 38 };
        int pick = -1;
        for (int i = 0; i < 4 && pick < 0; i++) {
            bool used = false;
            for (int j = 0; j < missingCount; j++) if (missing[j].name == nm[i] && missing[j].active) used = true;
            if (!used) pick = i;
        }
        if (pick < 0) { cout << "  All sample missing flights are already active.\n"; return; }
        addMissingFlight(nm[pick], graph.findSector(sc[pick]), win[pick], th[pick]);
    }
    else {
        testCounter++;
        string call = (p == 1) ? "NA-" + to_string(700 + testCounter) : "BB-" + to_string(600 + testCounter);
        string type = (p == 1) ? "MiG-21" : "Airbus-A320neo";
        string line = (p == 1) ? "NullAir" : "BlackBox";
        int fuel = (p == 5) ? 6 : 15;
        Flight* f = makeFlight(call, type, line, "Unknown", "Faisalabad", 100, fuel,
            randomSector(), randomRunway(), p);
        if (!registerFlight(f)) return;
        announceFlight(f);
    }
    history.logCommand("ADD EMERGENCY " + priorityName(p), "", tick);
    actionsLeft--;
}

// moves a flight that was picked by queue/heap or by the player towards a runway
void startLanding(Flight* f, const Route& route) {
    f->status = 1;
    f->travelLeft = route.cost > 0 ? route.cost : 1;
    router.printRoute(route);
    if (f->fuelRemaining < route.cost)
        cout << "  WARNING: " << f->callsign << " may not have enough fuel for this route!\n";
}

void processNextLanding() {   // process nect aircraft waiting
    int cost = routingCost();
    if (!canAct(cost))
        return;
    Flight* peek = landing.peekNext();
    if (peek == nullptr) {
        cout << "  No flights are waiting to land.\n";
        return;
    }
    if (peek->priorityLevel <= 2) {  // craft has war or jijack
        cout << "  Next in line is " << peek->callsign << " (" << priorityName(peek->priorityLevel) << "). It must be intercepted with option [09].\n";
        return;
    }
    Flight* f = landing.takeNext();  // remove craft from landing queue  store ind in f
    int src = graph.findSector(f->currentSector);
    int dst = graph.findSector(f->assignedRunway);
    Route route = router.findFastestRoute(src, dst);
    if (route.cost < 0) {
        landing.addFlight(f);
        wrongCommand(f->callsign + " cannot reach " + f->assignedRunway + ". Reroute it with [08].");
        return;
    }
    cout << "  CRO: \"" << f->callsign << ", cleared for landing " << f->assignedRunway << ".\"\n";
    cout << "  " << f->callsign << ": \"Wilco, cleared " << f->assignedRunway << ", " << f->callsign << ".\"\n";
    startLanding(f, route);
    history.logCommand("PROCESS NEXT LANDING", f->callsign, tick);
    actionsLeft -= cost;
}
void findRoute() {  // find fastest route use dij 
    int cost = routingCost();
    if (!canAct(cost))
        return;
    int src = askSector("From sector: ");
    if (src < 0)
        return;
    int dst = askRunway();
    if (dst < 0)
        return;
    Route r = router.findFastestRoute(src, dst);
    router.printRoute(r);
    history.logCommand("DIJKSTRA", "", tick);
    actionsLeft -= cost;
}