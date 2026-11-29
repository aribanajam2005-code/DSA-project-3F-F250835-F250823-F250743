
//  MODULE 11 : Leaderboard (file persistence)

class LeaderBoard {
    string file;
public:
    LeaderBoard() { file = "leaderboard.txt"; }
    // save new game result 
    void saveResult(const string& cro, const string& result, int cred, int ticks,
        int crashes, int hijacks, int breaches) {
        int number = 1;   // record number 
        ifstream in(file.c_str());

        if (in.is_open()) {
            string line;
            while (getline(in, line)) // count existing records 
                if (!trim(line).empty() && line[0] != '#')
                    number++;
            in.close();
        }

        bool newFile = !ifstream(file.c_str()).is_open();  // check for new file
        ofstream out(file.c_str(), ios::app);
        if (!out.is_open()) { cout << "Could not write leaderboard file!\n"; return; }
        if (newFile) out << "#|CRO|Result|Cred|Ticks|Crash|Hijack|Breach|Date\n";
        // get current time and date 
        time_t now = time(0); 
        char buf[40];
        struct tm timeInfo;

        if (localtime_s(&timeInfo, &now) == 0)
            strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &timeInfo);
        else
            buf[0] = '\0';
        out << number << "|" << cro << "|" << result << "|" << cred << "|" << ticks << "|"
            << crashes << "|" << hijacks << "|" << breaches << "|" << buf << "\n";  // save result in file 
        out.close();
    }
    
    void displayLeaderboard() {
        ifstream in(file.c_str());
        if (!in.is_open()) 
        { cout << "\n  No leaderboard yet. Play a game first!\n"; return; }
        const int MAXE = 500;   // maximum records
        string name[MAXE], result[MAXE], date[MAXE];
        int cred[MAXE], ticks[MAXE], crash[MAXE], hijack[MAXE], breach[MAXE];
        int n = 0;
        string line;
        // read saved records 
        while (getline(in, line) && n < MAXE) { 
            line = trim(line);   // remove extra spaces 
            if (line.empty() || line[0] == '#') continue;  // skip empty and header lines 
            string part[9];
            int p = 0; 
            string cur = "";
            for (int i = 0; i <= (int)line.size(); i++) {      // split by '|'
                if (i == (int)line.size() || (line[i] == '|' && p < 8)) 
                { part[p++] = cur; cur = ""; }
                else 
                    cur += line[i];
            }
            if (p < 9) continue;                               // damaged line -> skip
            int c, t, cr, hj, br;
            if (!parseInt(part[3], c) || !parseInt(part[4], t) || !parseInt(part[5], cr) ||
                !parseInt(part[6], hj) || !parseInt(part[7], br))
                continue;
            // store valid records 
            name[n] = part[1];
            result[n] = part[2]; 
            cred[n] = c;
            ticks[n] = t;
            crash[n] = cr;
            hijack[n] = hj;
            breach[n] = br;
            date[n] = part[8];

            n++; // move to next record position
        }
        in.close();
        // bubble sort : WIN first, higher credibility, more ticks, newer date
        for (int i = 0; i < n - 1; i++)
            for (int j = 0; j < n - 1 - i; j++) {
                bool swapNeeded = false;
                int a = j, b = j + 1; 
                // compare records using ranking rules 
                if (result[a] != result[b])
                    swapNeeded = (result[b] == "WIN");
                else if (cred[a] != cred[b]) 
                    swapNeeded = cred[b] > cred[a];
                else if (ticks[a] != ticks[b])
                    swapNeeded = ticks[b] > ticks[a];
                else
                    swapNeeded = date[b] > date[a];
                if (swapNeeded) {  // swap  
                    string t1 = name[a]; name[a] = name[b]; name[b] = t1;
                    t1 = result[a]; result[a] = result[b]; result[b] = t1;
                    t1 = date[a]; date[a] = date[b]; date[b] = t1;
                    int t2 = cred[a]; cred[a] = cred[b]; cred[b] = t2;
                    t2 = ticks[a]; ticks[a] = ticks[b]; ticks[b] = t2;
                    t2 = crash[a]; crash[a] = crash[b]; crash[b] = t2;
                    t2 = hijack[a]; hijack[a] = hijack[b]; hijack[b] = t2;
                    t2 = breach[a]; breach[a] = breach[b]; breach[b] = t2;
                }
            }
        cout << "\n==================== LEADERBOARD ====================\n";
        if (n == 0) cout << "  (no results yet)\n";
        else cout << "  #   CRO            Result  Cred  Ticks  Crash  Hijack  Breach  Date\n";
        for (int i = 0; i < n; i++) {
            string row = "  " + to_string(i + 1);
            while (row.size() < 6) row += ' ';  // align columns 
            row += name[i];
            while (row.size() < 21) row += ' ';
            row += result[i];
            while (row.size() < 29) row += ' ';
            row += to_string(cred[i]);
            while (row.size() < 35) row += ' ';
            row += to_string(ticks[i]);
            while (row.size() < 42) row += ' ';
            row += to_string(crash[i]);
            while (row.size() < 49) row += ' ';
            row += to_string(hijack[i]);
            while (row.size() < 57) row += ' ';
            row += to_string(breach[i]);
            while (row.size() < 65) row += ' ';
            row += date[i];
            cout << row << "\n"; // print record 
        }
        cout << "=====================================================\n";
    }
};
// display file contents 
void showFile(const string& filename) {
    ifstream in(filename.c_str());
    if (!in.is_open()) { cout << "  (file " << filename << " not found)\n"; return; }
    string line;
    cout << "\n";
    while (getline(in, line)) { // read file line by line 
        if (!line.empty() && line[0] == '#')
            continue;
        if (line.find('=') != string::npos && line.find("---") == string::npos && line.find(' ') == string::npos) 
            continue;
        cout << line << "\n";
    }
    cout << "\n";
}