/* ==================================================================
   ASTRO'S ALGORITHMIC QUEST
   Made by Nafees Munsarim, an updated version of Algorithms Lab Project
   ------------------------------------------------------------------
   The whole game is in this ONE file.

   HOW TO RUN
     In an IDE (NetBeans, Code::Blocks, Dev-C++, VS Code, ...):
         put this main.cpp in a C++ project and press Build and Run.
     On the command line:
         g++ main.cpp -o astro_quest
         ./astro_quest                (Windows: astro_quest.exe)

   Nothing else is needed: the main world is built into this file.
   Optional: a "worlds" folder next to the game holds more world files
   (switch worlds in EXTRAS). Scores are saved in hall_of_fame.txt and
   your settings in astro_settings.txt, in the folder the game runs in.
   Very old compilers: turn on C++11 (add the option -std=c++11).

   CONTENTS  (search for "PART 4" etc. to jump to a part)
     PART 1   Settings, colors and the list of all functions
     PART 2   Screen and input helpers (colors, animations, safe input)
     PART 3   World files + the built-in world
     PART 4   Level 1 - Space Flight ........ Bellman-Ford
     PART 5   Level 2 - Airlock Door ........ Longest Common Subsequence
     PART 6   Level 3 - Rescue Maze ......... Breadth-First Search
     PART 7   Level 4 - Cargo Bay ........... Fractional Knapsack
     PART 8   Level 5 - Signal Home ......... Huffman Coding
     PART 9   Level 6 - Network Rebuild ..... Kruskal + Disjoint Sets
     PART 10  Level 7 - Firewall Hack ....... Binary Search
     PART 11  Level 8 - Launch Sequence ..... Topological Sort (Kahn)
     PART 12  Final   - Hall of Fame ........ Merge Sort
     PART 13  Menus, the mission and main()
   ================================================================== */

// Windows-only headers come first (before "using namespace std")
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <direct.h>      // _getcwd
#else
#include <unistd.h>      // usleep, getcwd
#endif

#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <queue>
#include <utility>
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <ctime>
#include <cctype>
using namespace std;

/* ==================================================================
   PART 1  -  SETTINGS, COLORS AND THE LIST OF ALL FUNCTIONS
   ------------------------------------------------------------------
   The functions are listed here first, so every part below can use
   every other part, no matter in which order they are written.
   ================================================================== */

// ---------------- Limits (same as the original lab task) ----------------
const int INF          = 1000000000;   // "infinity" for shortest paths
const int MAX_PLACES   = 100;
const int MAX_ROUTES   = 1000;
const int MAX_CODE     = 100;
const int MAX_MAZE     = 50;
const int MAX_ITEMS    = 100;
const int MAX_STATIONS = 100;
const int MAX_LINKS    = 1000;
const int MAX_TASKS    = 50;
const int MAX_RULES    = 500;
const int MAX_PLAYERS  = 10000;
const int PERFECT_BONUS = 20;          // bonus for matching the Mission Computer

// ---------------- Color codes (use them with paint) ----------------
const string GREEN     = "1;92";
const string CYAN      = "1;96";
const string BLUE      = "1;94";
const string MAGENTA   = "1;95";
const string YELLOW    = "1;93";
const string RED       = "1;91";
const string WHITE     = "1;97";
const string GRAY      = "90";
const string DIM_GREEN = "32";

// ---------------- Settings ----------------
bool useColors = true;                       // ANSI colors on/off
bool useAnimation = true;                    // typing effect on/off
vector<string> earnedBadges;                 // badges won in the current mission
const string HALL_FILE = "hall_of_fame.txt";
const string SETTINGS_FILE = "astro_settings.txt";
const string BUILT_IN_WORLD = "built-in world";   // used when no world file is found
string worldFileName = BUILT_IN_WORLD;       // the world being played (change it in EXTRAS)

// ---------------- PART 2: screen and input helpers ----------------
void initConsole();
void sleepMs(int ms);
string paint(const string &text, const string &colorCode);
string padRight(const string &text, int width);
string formatNumber(double value);
string trimLine(string line);
string toUpperCase(string text);
string currentFolder();
string fullPath(const string &fileName);
void typeText(const string &text, int msPerChar = 12);
void hackerLine(const string &text);
void clearScreen();
void waitForEnter();
string readLine(const string &prompt);
int readInt(const string &prompt, int low, int high);
bool askYesNo(const string &prompt);
void printTitleBanner(bool animate);
void printLevelBanner(const string &label, const string &title,
                      const string &algorithm, const string &module);
void printAlgoIntel(const vector<string> &lines);
void printResult(bool good, const string &text);
void loadingBar(const string &label);
void awardBadge(const string &badge);
bool loadSettings();
void saveSettings();
void displayCheck();

// ---------------- PART 3: world files ----------------
bool loadSectionFrom(const string &fileName, const string &sectionName,
                     stringstream &data, bool showError);
bool loadSection(const string &sectionName, stringstream &data,
                 bool showError = true);
bool fileExists(const string &fileName);
string findWorldFile(string name);
void chooseWorldFile();

// ---------------- PARTS 4-11: the levels (each returns the points earned) ----------------
int level1Flight();      // returns -1 when the star map is broken (GAME OVER)
int level2Door();
int level3Maze();
int level4Cargo();
int level5Signal();
int level6Network();
int level7Firewall();
int level8Launch();
void huffmanDecodeDemo();   // extra feature (PART 8)

// ---------------- PART 12: Hall of Fame ----------------
void showHallOfFame(const string &newPilotName, int newPilotScore);
void resetHallOfFame();

/* ==================================================================
   PART 2  -  SCREEN AND INPUT HELPERS
   ------------------------------------------------------------------
   colors, text effects, banners, saved settings and safe keyboard input
   ================================================================== */

// Prepares the terminal. On Windows 10/11 this switches on color codes.
void initConsole() {
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode)) {
        // 0x0004 = ENABLE_VIRTUAL_TERMINAL_PROCESSING (ANSI colors)
        if (!SetConsoleMode(out, mode | 0x0004)) {
            useColors = false;   // very old Windows console: no colors
        }
    }
#endif
}

// ---------------- Saved settings (astro_settings.txt) ----------------
// Returns false the first time the game runs (nothing saved yet)
bool loadSettings() {
    ifstream in(SETTINGS_FILE.c_str());
    if (!in) {
        return false;
    }
    string key;
    int value;
    while (in >> key >> value) {
        if (key == "COLORS") useColors = (value != 0);
        if (key == "ANIMATIONS") useAnimation = (value != 0);
    }
    return true;
}

void saveSettings() {
    ofstream out(SETTINGS_FILE.c_str());
    if (out) {
        out << "COLORS " << (useColors ? 1 : 0) << "\n";
        out << "ANIMATIONS " << (useAnimation ? 1 : 0) << "\n";
    }
}

/* First start only: some terminals (for example old Windows consoles or an
   IDE output window) cannot show colors and print codes like [92m instead.
   We ask once and remember the answer in astro_settings.txt. */
void displayCheck() {
    useColors = false;                      // plain text while we ask
    cout << "\n  DISPLAY CHECK (asked only the first time)\n\n";
    cout << "        -> \033[1;92mASTRO\033[0m <-\n\n";
    useColors = askYesNo("  Is the word ASTRO GREEN, with no strange symbols around it? (Y/N) > ");
    saveSettings();
    cout << "  Colors " << (useColors ? "ON" : "OFF") << ". You can change this later in SETTINGS.\n";
    sleepMs(900);
}

void sleepMs(int ms) {
    if (ms <= 0) {
        return;
    }
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

// Wraps text in an ANSI color code, e.g. paint("OK", GREEN)
string paint(const string &text, const string &colorCode) {
    if (!useColors) {
        return text;
    }
    return "\033[" + colorCode + "m" + text + "\033[0m";
}

// Adds spaces on the right so columns line up (cuts text that is too long)
string padRight(const string &text, int width) {
    if ((int)text.length() >= width) {
        return text.substr(0, width);
    }
    return text + string(width - text.length(), ' ');
}

// 6 -> "6", 3.5 -> "3.5", 62.999999 -> "63"
string formatNumber(double value) {
    double rounded = floor(value + 0.5);
    if (fabs(value - rounded) < 1e-6) {
        stringstream whole;
        whole << (long long)rounded;
        return whole.str();
    }
    stringstream ss;
    ss << fixed << setprecision(2) << value;
    string text = ss.str();
    while (!text.empty() && text[text.length() - 1] == '0') {
        text.erase(text.length() - 1);
    }
    if (!text.empty() && text[text.length() - 1] == '.') {
        text.erase(text.length() - 1);
    }
    return text;
}

// Removes spaces, tabs, '\r' (Windows line endings) and a UTF-8 BOM
string trimLine(string line) {
    if (line.length() >= 3 && (unsigned char)line[0] == 0xEF &&
        (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) {
        line = line.substr(3);   // Notepad sometimes adds these 3 bytes
    }
    int start = 0;
    int end = (int)line.length() - 1;
    while (start <= end && (line[start] == ' ' || line[start] == '\t' || line[start] == '\r')) {
        start++;
    }
    while (end >= start && (line[end] == ' ' || line[end] == '\t' || line[end] == '\r')) {
        end--;
    }
    return line.substr(start, end - start + 1);
}

string toUpperCase(string text) {
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] >= 'a' && text[i] <= 'z') {
            text[i] = text[i] - 'a' + 'A';
        }
    }
    return text;
}

// The folder the game runs in (this is where hall_of_fame.txt is saved)
string currentFolder() {
    char buffer[2048];
#ifdef _WIN32
    if (_getcwd(buffer, sizeof(buffer)) != NULL) {
        return string(buffer);
    }
#else
    if (getcwd(buffer, sizeof(buffer)) != NULL) {
        return string(buffer);
    }
#endif
    return ".";
}

// "hall_of_fame.txt" -> "C:\Users\...\AstrosAlgorithmicQuest\hall_of_fame.txt"
string fullPath(const string &fileName) {
#ifdef _WIN32
    return currentFolder() + "\\" + fileName;
#else
    return currentFolder() + "/" + fileName;
#endif
}

// Prints text one character at a time, like a hacker terminal
void typeText(const string &text, int msPerChar) {
    if (!useAnimation) {
        cout << text << flush;
        return;
    }
    bool insideColorCode = false;
    for (int i = 0; i < (int)text.length(); i++) {
        char ch = text[i];
        cout << ch;
        if (ch == '\033') {
            insideColorCode = true;          // do not pause inside a color code
        } else if (insideColorCode) {
            if (ch == 'm') {
                insideColorCode = false;
            }
        } else if (ch != ' ') {
            cout << flush;
            sleepMs(ch == '\n' ? msPerChar * 3 : msPerChar);
        }
    }
    cout << flush;
}

// "> text" in green, typed out
void hackerLine(const string &text) {
    typeText(paint("  > ", GREEN) + paint(text, DIM_GREEN) + "\n", 6);
}

void clearScreen() {
    if (useColors) {
        cout << "\033[2J\033[H" << flush;   // ANSI: clear screen, cursor to top
    } else {
        cout << "\n\n";
    }
}

/* All keyboard input goes through readLine (getline), so names and
   answers may contain spaces. If the input is closed (Ctrl+Z / Ctrl+D)
   the game ends politely instead of looping forever. */
string readLine(const string &prompt) {
    cout << prompt << flush;
    string line;
    if (!getline(cin, line)) {
        cout << "\n" << paint("  [ input closed - shutting down. bye, pilot! ]", GRAY) << endl;
        exit(0);
    }
    return trimLine(line);
}

void waitForEnter() {
    readLine(paint("\n  [ press ENTER to continue ]", GRAY));
}

// Keeps asking until the player types a whole number from low to high
int readInt(const string &prompt, int low, int high) {
    while (true) {
        string text = readLine(prompt);
        stringstream ss(text);
        int value;
        string extra;
        if (ss >> value && !(ss >> extra) && value >= low && value <= high) {
            return value;
        }
        stringstream msg;
        msg << "  >> Type a number from " << low << " to " << high << ".";
        cout << paint(msg.str(), RED) << endl;
    }
}

bool askYesNo(const string &prompt) {
    while (true) {
        string answer = toUpperCase(readLine(prompt));
        if (answer == "Y" || answer == "YES") {
            return true;
        }
        if (answer == "N" || answer == "NO") {
            return false;
        }
        cout << paint("  >> Please type Y or N.", RED) << endl;
    }
}

// ------------------------------------------------------------------
// The big title. Drawn once with a "decrypting" glitch effect.
// ------------------------------------------------------------------
const int TITLE_LINES = 11;
const char *TITLE_ART[TITLE_LINES] = {
    "      ___    _____ ______ ____   ____  _  _____",
    "     /   |  / ___//_  __// __ \\ / __ \\( )/ ___/",
    "    / /| |  \\__ \\  / /  / /_/ // / / /|/ \\__ \\",
    "   / ___ | ___/ / / /  / _, _// /_/ /   ___/ /",
    "  /_/  |_|/____/ /_/  /_/ |_| \\____/   /____/",
    "         -=[ A L G O R I T H M I C ]=-",
    "          ____   __  __ ______ _____ ______",
    "         / __ \\ / / / // ____// ___//_  __/",
    "        / / / // / / // __/   \\__ \\  / /",
    "       / /_/ // /_/ // /___  ___/ / / /",
    "       \\___\\_\\\\____//_____/ /____/ /_/"
};
const char *TITLE_COLORS[TITLE_LINES] = {
    "1;96", "1;96", "1;36", "1;94", "1;94",     // ASTRO'S : neon cyan -> blue
    "1;97",                                     // ALGORITHMIC : white
    "1;95", "1;95", "1;35", "1;35", "35"        // QUEST : neon magenta
};

void printTitleBanner(bool animate) {
    string clearToEnd = useColors ? "\033[K" : "";
    cout << paint("  root@astro-net:~# ", GREEN)
         << paint("./algorithmic_quest --breach --target=station_omega", DIM_GREEN) << "\n";
    // "ASTRO'S" written in binary (ASCII codes) - a little hacker easter egg
    cout << paint("  01000001 01010011 01010100 01010010 01001111 00100111 01010011", GRAY) << "\n\n";

    if (animate && useColors && useAnimation) {
        const string noise = "!@#$%&*?<>/\\|01{}[]=+";
        for (int frame = 0; frame < 9; frame++) {
            for (int r = 0; r < TITLE_LINES; r++) {
                string line = TITLE_ART[r];
                for (int i = 0; i < (int)line.length(); i++) {
                    // early frames are mostly noise, later frames mostly real letters
                    if (line[i] != ' ' && rand() % 9 >= frame) {
                        line[i] = noise[rand() % noise.length()];
                    }
                }
                cout << "\r" << paint(line, frame % 3 == 0 ? GREEN : TITLE_COLORS[r]) << clearToEnd << "\n";
            }
            cout << flush;
            sleepMs(55);
            cout << "\033[" << TITLE_LINES << "A";   // cursor back up to redraw
        }
    }
    for (int r = 0; r < TITLE_LINES; r++) {
        cout << "\r" << paint(TITLE_ART[r], TITLE_COLORS[r]) << clearToEnd << "\n";
    }
    cout << paint("\n  ::::: hack the galaxy :: rescue the crew :: 8 algorithms :::::", GRAY) << "\n";
}

void printLevelBanner(const string &label, const string &title,
                      const string &algorithm, const string &module) {
    string border = "  +" + string(62, '=') + "+";
    cout << "\n" << paint(border, MAGENTA) << "\n";
    cout << paint("  |", MAGENTA) << paint(padRight("  " + label + "  //  " + title, 62), WHITE)
         << paint("|", MAGENTA) << "\n";
    cout << paint("  |", MAGENTA) << paint(padRight("  algorithm: " + algorithm, 62), CYAN)
         << paint("|", MAGENTA) << "\n";
    cout << paint(border, MAGENTA) << "\n";
    hackerLine("loading module " + module + " ... OK");
}

void printAlgoIntel(const vector<string> &lines) {
    cout << "\n" << paint("  .--[ ALGO INTEL ]" + string(46, '-'), CYAN) << "\n";
    for (int i = 0; i < (int)lines.size(); i++) {
        cout << paint("  | ", CYAN) << lines[i] << "\n";
    }
    cout << paint("  '" + string(63, '-'), CYAN) << "\n";
}

// [+] good news in green, [-] bad news in red
void printResult(bool good, const string &text) {
    if (good) {
        cout << paint("  [+] " + text, GREEN) << endl;
    } else {
        cout << paint("  [-] " + text, RED) << endl;
    }
}

void loadingBar(const string &label) {
    cout << "  " << paint(padRight(label, 28), DIM_GREEN) << " [";
    for (int i = 0; i < 20; i++) {
        cout << paint("#", GREEN) << flush;
        if (useAnimation) {
            sleepMs(18);
        }
    }
    cout << "] " << paint("OK", GREEN) << endl;
}

void awardBadge(const string &badge) {
    earnedBadges.push_back(badge);
    cout << paint("  *** BADGE UNLOCKED: [" + badge + "] ***", YELLOW) << endl;
}

/* ==================================================================
   PART 3  -  WORLD FILES + THE BUILT-IN WORLD
   ------------------------------------------------------------------
   A world file is a text file split into sections such as [FLIGHT],
   [DOOR] or [MAZE]. Each level asks for its own section.
   Empty lines and comment lines (starting with //) are skipped, and
   Windows line endings are handled by trimLine().
   The main world is also built into the game, so it runs from this
   one file even when there is no worlds folder next to it.
   ================================================================== */

// The built-in main world (the same data as worlds/astro_world.txt)
const char *BUILT_IN_WORLD_TEXT = R"WORLD(
// ================================================================
//  ASTRO'S ALGORITHMIC QUEST - main world (the default world)
//  Lines that start with // are comments. Empty lines are skipped.
//  Levels 1-6 use the original Algorithms Lab sample data.
//  [FIREWALL] and [LAUNCH] are the data for the two new levels.
// ================================================================

// Level 1 - Bellman-Ford. "from to fuel", a negative fuel = gravity boost
[FLIGHT]
FUEL 50
PLACES 7
0 Earth_Base
1 Moon_Camp
2 Mars_Gate
3 Asteroid_Belt
4 Ice_Planet
5 Comet_Road
6 Station_Omega
ROUTES 10
0 1 4
0 2 2
1 3 3
1 4 7
2 4 1
2 5 5
3 2 -6
3 5 -2
4 6 3
5 6 4

// Level 2 - LCS
[DOOR]
CODE ASTRONAUT

// Level 3 - BFS. A = start, C = crew, # = wall
[MAZE]
ROWS 7
COLS 9
OXYGEN 20
A..#.....
.#.#.###.
.#...#...
.####.#.#
......#..
#.###.##.
...#....C

// Level 4 - Fractional knapsack. "name weight value"
[CARGO]
CAPACITY 15
ITEMS 5
Moon_Dust 5 60
Liquid_Fuel 8 80
Star_Powder 4 56
Space_Sand 6 30
Ice_Crystal 3 27

// Level 5 - Huffman coding
[MESSAGE]
TEXT CREW IS SAFE COMING HOME

// Level 6 - Kruskal. "station station cost"
[NETWORK]
BUDGET 60
STATIONS 6
Alpha Beta Gamma Delta Echo Zeta
LINKS 10
Alpha Beta 7
Alpha Gamma 9
Alpha Zeta 14
Beta Gamma 10
Beta Delta 15
Gamma Delta 11
Gamma Zeta 2
Delta Echo 6
Echo Zeta 8
Beta Zeta 12

// Level 7 - Binary search. The secret port is random from LOW to HIGH.
// Add a line like "SECRET 737" to fix it (handy for a demo video).
[FIREWALL]
LOW 1
HIGH 1000

// Level 8 - Topological sort. A rule "A B" means A must be done BEFORE B.
[LAUNCH]
TASKS 7
Engines
Navigation
Liftoff
Power_Core
Shields
Fuel_Pumps
Life_Support
RULES 9
Power_Core Life_Support
Power_Core Fuel_Pumps
Power_Core Navigation
Power_Core Shields
Fuel_Pumps Engines
Navigation Engines
Engines Liftoff
Shields Liftoff
Life_Support Liftoff

// Hall of Fame - the starting rivals (in the order they joined).
// Used only until hall_of_fame.txt exists. Names may contain spaces.
[HALL]
PLAYERS 12
Nova 690
Luna 600
Orbit 505
Comet 690
Rocket 555
Meteor 400
Galaxy 735
Pixel 455
Byte 345
Glitch 290
Rookie 230
Cadet 170
)WORLD";

bool fileExists(const string &fileName) {
    ifstream file(fileName.c_str());
    return file.good();
}

// Copies the data lines of one section (for example "[FLIGHT]") into 'data'
bool readSection(istream &in, const string &sectionName, stringstream &data) {
    string line;
    bool found = false;
    while (getline(in, line)) {
        line = trimLine(line);
        if (line.empty() || line.substr(0, 2) == "//") {
            continue;                           // skip empty and comment lines
        }
        if (!found) {
            if (toUpperCase(line) == sectionName) {
                found = true;                   // our section starts here
            }
        } else {
            if (line[0] == '[') {
                break;                          // the next section has started
            }
            data << line << "\n";
        }
    }
    return found;
}

/* Finds one section in a world file (or in the built-in world) and
   copies only its data lines into 'data'. */
bool loadSectionFrom(const string &fileName, const string &sectionName,
                     stringstream &data, bool showError) {
    bool found = false;
    if (fileName == BUILT_IN_WORLD) {
        stringstream builtIn(BUILT_IN_WORLD_TEXT);     // the world inside the program
        found = readSection(builtIn, sectionName, data);
    } else {
        ifstream file(fileName.c_str());
        if (!file) {
            if (showError) {
                cout << paint("  Error: could not open " + fileName, RED) << endl;
            }
            return false;
        }
        found = readSection(file, sectionName, data);
    }
    if (!found && showError) {
        cout << paint("  Error: " + sectionName + " section not found in " + fileName, RED) << endl;
    }
    return found;
}

// Same as above, for the world that is being played
bool loadSection(const string &sectionName, stringstream &data, bool showError) {
    return loadSectionFrom(worldFileName, sectionName, data, showError);
}

/* Finds a world file from what the player typed. It also looks inside
   the worlds folder and adds ".txt", so "test_world_1" is enough.
   "built-in" selects the world inside the program. Returns "" if nothing
   was found. */
string findWorldFile(string name) {
    name = trimLine(name);
    if (name.length() >= 2 && name[0] == '"' && name[name.length() - 1] == '"') {
        name = name.substr(1, name.length() - 2);   // drag & drop adds quotes
    }
    if (name.empty()) {
        return "";
    }
    string upper = toUpperCase(name);
    if (upper == "BUILT-IN" || upper == "BUILTIN" || upper == "BUILT IN" || upper == "BUILT-IN WORLD") {
        return BUILT_IN_WORLD;
    }
    string tries[6] = { name, "worlds/" + name, name + ".txt", "worlds/" + name + ".txt",
                        "../worlds/" + name, "../worlds/" + name + ".txt" };
    for (int i = 0; i < 6; i++) {
        if (fileExists(tries[i])) {
            return tries[i];
        }
    }
    return "";
}

// EXTRAS: lets the player pick another world (ENTER keeps the current one)
void chooseWorldFile() {
    while (true) {
        string name = readLine("  World to load (ENTER = keep " + worldFileName + ") > ");
        if (name.empty()) {
            return;
        }
        string found = findWorldFile(name);
        if (found != "") {
            worldFileName = found;
            printResult(true, "World loaded: " + worldFileName);
            return;
        }
        printResult(false, "Could not find '" + name + "'. World files live in the 'worlds' folder.");
    }
}

/* ==================================================================
   PART 4
   ------------------------------------------------------------------
   LEVEL 1 - SPACE FLIGHT                               (Bellman-Ford)
   ------------------------------------------------------------------
   Story : fly from Earth_Base (place 0) to Station_Omega (last place).
   Player: YOU pick every jump. Some routes have a negative fuel cost:
           gravity boosts that GIVE fuel back.
   Algo  : before take-off the Mission Computer runs Bellman-Ford to
           1) check the map for fuel loops (negative cycles) and
           2) find the cheapest route, which is used to grade you.
   Points: fuel left when you dock (+20 if your route was perfect).
   Only this level can end the whole mission (broken map, no route,
   or not enough fuel even on the best route).
   ================================================================== */

// One one-way flight route
struct Route {
    int from;
    int to;
    int fuel;
};

/* Bellman-Ford.
   Relaxing a route asks: "is going through 'from' a cheaper way to
   reach 'to'?" After (numPlaces - 1) passes every cheapest cost is
   known. If pass number numPlaces can STILL improve a place, the map
   has a fuel loop (negative cycle) and false is returned. */
bool bellmanFord(int numPlaces, const vector<Route> &routes, int src,
                        vector<int> &minFuel, vector<int> &parent, int &loopPlace) {
    minFuel.assign(numPlaces, INF);
    parent.assign(numPlaces, -1);      // -1 = no parent yet
    minFuel[src] = 0;

    for (int pass = 1; pass <= numPlaces; pass++) {
        bool changed = false;
        for (int i = 0; i < (int)routes.size(); i++) {
            int u = routes[i].from;
            int v = routes[i].to;
            int w = routes[i].fuel;
            if (minFuel[u] != INF && minFuel[u] + w < minFuel[v]) {
                minFuel[v] = minFuel[u] + w;      // relax the route
                parent[v] = u;
                changed = true;
                if (pass == numPlaces) {          // the extra pass still improves
                    loopPlace = v;
                    return false;
                }
            }
        }
        if (!changed) {
            break;      // nothing changed: every answer is already final
        }
    }
    return true;
}

/* Extra feature (Fuel loop): prints the places that form the loop.
   Walking back through parent[] numPlaces times always lands inside
   the loop. From there we walk around it once. */
void printFuelLoop(int startPlace, const vector<int> &parent, int numPlaces,
                          const vector<string> &names, const vector<Route> &routes) {
    int place = startPlace;
    for (int i = 0; i < numPlaces && place != -1; i++) {
        place = parent[place];
    }
    if (place == -1) {
        cout << "  (the loop could not be traced)\n";
        return;
    }

    vector<int> loop;                  // collected backwards (we follow parent[])
    int current = place;
    do {
        loop.push_back(current);
        current = parent[current];
    } while (current != place && current != -1 && (int)loop.size() <= numPlaces);

    int loopFuel = 0;
    string text;
    for (int i = (int)loop.size() - 1; i >= 0; i--) {
        int from = loop[i];
        int to = (i > 0) ? loop[i - 1] : loop[loop.size() - 1];
        text += names[from] + " -> ";
        int cheapest = INF;            // cheapest route between these two places
        for (int r = 0; r < (int)routes.size(); r++) {
            if (routes[r].from == from && routes[r].to == to && routes[r].fuel < cheapest) {
                cheapest = routes[r].fuel;
            }
        }
        loopFuel += cheapest;
    }
    text += names[loop[loop.size() - 1]];
    cout << paint("  Fuel loop: ", YELLOW) << text << "\n";
    cout << "  One trip around the loop = " << loopFuel
         << " fuel (below 0, so fuel would never run out - impossible!)\n";
}

vector<int> pathFromParents(const vector<int> &parent, int destination) {
    vector<int> path;
    for (int place = destination; place != -1; place = parent[place]) {
        path.push_back(place);
    }
    reverse(path.begin(), path.end());
    return path;
}

// "Earth_Base -> Moon_Camp -> ..." (a new line after every 4 places)
string routeText(const vector<int> &path, const vector<string> &names) {
    string text;
    for (int i = 0; i < (int)path.size(); i++) {
        if (i > 0) {
            text += (i % 4 == 0) ? " ->\n               " : " -> ";
        }
        text += names[path[i]];
    }
    return text;
}

string costText(int fuel) {
    if (fuel >= 0) {
        return "costs " + to_string(fuel) + " fuel";
    }
    return "GIVES +" + to_string(-fuel) + " fuel (gravity boost!)";
}

void printStarMap(const vector<Route> &routes, const vector<string> &names) {
    if (routes.size() > 40) {
        cout << paint("  The star map has " + to_string(routes.size())
                      + " routes, so you will see the routes of each place as you fly.", GRAY) << "\n";
        return;
    }
    cout << "\n" << paint("  STAR MAP  (one-way routes)", CYAN) << "\n";
    for (int i = 0; i < (int)routes.size(); i++) {
        const Route &r = routes[i];
        cout << "   " << padRight(names[r.from], 15) << " -> " << padRight(names[r.to], 15) << " "
             << paint(costText(r.fuel), r.fuel < 0 ? GREEN : WHITE) << "\n";
    }
}

/* The player flies one jump at a time. Fuel can never drop below 0.
   Returns true when Astro docks, false when Astro is stranded. */
bool playerFlight(int numPlaces, const vector<Route> &routes, const vector<string> &names,
                         int startFuel, vector<int> &myPath, int &fuelLeft) {
    int destination = numPlaces - 1;
    int current = 0;
    int fuel = startFuel;
    int maxJumps = 2 * numPlaces;      // stops endless circling
    myPath.assign(1, current);

    while (current != destination) {
        vector<int> options;           // routes that leave the current place
        for (int i = 0; i < (int)routes.size(); i++) {
            if (routes[i].from == current) {
                options.push_back(i);
            }
        }

        cout << "\n  " << paint("POSITION: " + names[current], WHITE)
             << "   " << paint("FUEL: " + to_string(fuel), YELLOW)
             << "   " << paint("JUMPS: " + to_string(myPath.size() - 1), GRAY) << "\n";

        if (options.empty()) {
            printResult(false, "No routes leave " + names[current] + ". Dead end!");
            return false;
        }
        if ((int)myPath.size() - 1 >= maxJumps) {
            printResult(false, "Autopilot override: you are flying in circles!");
            return false;
        }

        bool canAffordOne = false;
        for (int k = 0; k < (int)options.size(); k++) {
            const Route &r = routes[options[k]];
            bool affordable = (fuel - r.fuel >= 0);
            if (affordable) {
                canAffordOne = true;
            }
            string color = !affordable ? GRAY : (r.fuel < 0 ? GREEN : WHITE);
            cout << "   [" << (k + 1) << "] " << padRight(names[r.to], 16) << " "
                 << paint(costText(r.fuel) + (affordable ? "" : "  - not enough fuel"), color) << "\n";
        }
        if (!canAffordOne) {
            printResult(false, "Your tank is too empty for any jump!");
            return false;
        }

        int choice = readInt("  Jump to [1-" + to_string(options.size()) + "]: ", 1, (int)options.size());
        const Route &jump = routes[options[choice - 1]];
        if (fuel - jump.fuel < 0) {
            printResult(false, "Not enough fuel for that jump. Pick another route.");
            continue;
        }
        fuel -= jump.fuel;
        current = jump.to;
        myPath.push_back(current);
        typeText(paint("  ~~~> warping to " + names[current] + " ...", BLUE) + "\n", 4);
    }
    fuelLeft = fuel;
    return true;
}

int level1Flight() {
    // 'file' holds only the data lines of the [FLIGHT] section
    stringstream file;
    if (!loadSection("[FLIGHT]", file)) {
        return -1;
    }

    string word;
    int startFuel = 0, numPlaces = 0, numRoutes = 0;
    file >> word >> startFuel;
    file >> word >> numPlaces;
    if (!file || numPlaces <= 0 || numPlaces > MAX_PLACES) {
        printResult(false, "Error: invalid number of places in [FLIGHT].");
        return -1;
    }

    vector<string> names(numPlaces);
    for (int i = 0; i < numPlaces; i++) {
        names[i] = "Place_" + to_string(i);       // default name
    }
    for (int i = 0; i < numPlaces; i++) {
        int id;
        string name;
        file >> id >> name;
        if (file && id >= 0 && id < numPlaces) {
            names[id] = name;
        }
    }

    file >> word >> numRoutes;
    if (!file || numRoutes < 0 || numRoutes > MAX_ROUTES) {
        printResult(false, "Error: invalid number of routes in [FLIGHT].");
        return -1;
    }
    vector<Route> routes;
    int ignored = 0;
    for (int i = 0; i < numRoutes; i++) {
        Route r;
        file >> r.from >> r.to >> r.fuel;
        if (!file) {
            printResult(false, "Error: invalid route data in [FLIGHT].");
            return -1;
        }
        if (r.from < 0 || r.from >= numPlaces || r.to < 0 || r.to >= numPlaces) {
            ignored++;                             // unknown place: skip the route
            continue;
        }
        routes.push_back(r);
    }
    if (ignored > 0) {
        cout << paint("  Warning: " + to_string(ignored) + " route(s) use unknown places and were ignored.", YELLOW) << "\n";
    }

    int destination = numPlaces - 1;
    typeText("  Fly from " + paint(names[0], CYAN) + " to " + paint(names[destination], CYAN)
             + ". Tank: " + paint(to_string(startFuel) + " fuel", YELLOW) + ".\n", 8);

    // --- The Mission Computer checks the map before take-off ---
    hackerLine("scanning the star map with Bellman-Ford ...");
    vector<int> minFuel, parent;
    int loopPlace = -1;
    if (!bellmanFord(numPlaces, routes, 0, minFuel, parent, loopPlace)) {
        cout << "\n" << paint("  !!! BROKEN MAP !!!", RED) << "\n";
        printFuelLoop(loopPlace, parent, numPlaces, names, routes);
        cout << paint("  GAME OVER - this map cannot be trusted.", RED) << "\n";
        return -1;
    }
    if (minFuel[destination] == INF) {
        printResult(false, "No route reaches " + names[destination] + "!");
        cout << paint("  GAME OVER", RED) << "\n";
        return -1;
    }
    if (minFuel[destination] > startFuel) {
        printResult(false, "Not enough fuel! The best route needs " + to_string(minFuel[destination])
                    + " fuel, but Astro has only " + to_string(startFuel) + ".");
        cout << paint("  GAME OVER", RED) << "\n";
        return -1;
    }
    int bestFuel = minFuel[destination];
    hackerLine("map is safe. the best route needs only " + to_string(bestFuel) + " fuel. can you find it?");

    // --- The player flies ---
    printStarMap(routes, names);
    vector<int> myPath;
    int fuelLeft = 0;
    bool docked = playerFlight(numPlaces, routes, names, startFuel, myPath, fuelLeft);

    int points = 0;
    cout << "\n";
    if (!docked) {
        printResult(false, "MAYDAY! A rescue tug tows Astro to " + names[destination] + ".");
        printResult(false, "You still reach the station, but this level gives 0 points.");
    } else {
        int fuelUsed = startFuel - fuelLeft;
        cout << paint("  *** DOCKED AT " + toUpperCase(names[destination]) + " ***", GREEN) << "\n";
        cout << "  Your route : " << routeText(myPath, names) << "\n";
        cout << "  Fuel used  : " << fuelUsed << "    Fuel left: " << fuelLeft << "\n";
        points = fuelLeft;
        if (fuelUsed == bestFuel) {
            printResult(true, "PERFECT ROUTE! You matched the Mission Computer. +" + to_string(PERFECT_BONUS) + " bonus");
            points += PERFECT_BONUS;
            awardBadge("PATHFINDER");
        } else {
            printResult(false, "Close! The best route uses " + to_string(fuelUsed - bestFuel) + " less fuel.");
        }
    }

    cout << "\n  " << paint("Mission Computer (Bellman-Ford) best route - " + to_string(bestFuel) + " fuel:", CYAN) << "\n";
    cout << "  Best route : " << routeText(pathFromParents(parent, destination), names) << "\n";

    printAlgoIntel({
        "Bellman-Ford relaxes EVERY route, (places - 1) times.",
        "Relax = if (cost to A) + (route A->B) < (best cost to B), update B.",
        "It handles negative fuel (gravity boosts) that greedy picks miss.",
        "One extra pass that still improves something = a fuel loop.",
        "Time: O(V x E)  (V = places, E = routes)."
    });
    return points;
}

/* ==================================================================
   PART 5
   ------------------------------------------------------------------
   LEVEL 2 - AIRLOCK DOOR          (Longest Common Subsequence, DP)
   ------------------------------------------------------------------
   Story : the station airlock is sealed with a secret code word.
   Player: types a guess. 3 attempts.
   Algo  : LCS counts how many letters of the guess appear in the code
           IN THE SAME ORDER (gaps are allowed). A dynamic programming
           table dp[i][j] holds the best match of the first i code
           letters with the first j guess letters.
   Points: 10 per matching letter + 10 for every attempt left over.
   ================================================================== */

/* Fills the LCS table, then walks back through it to find WHICH letters
   matched. usedInSecret[i] is true if secret[i] is part of the match. */
int calculateLCS(const string &secret, const string &player,
                        string &matched, vector<bool> &usedInSecret) {
    int n = secret.length();
    int m = player.length();
    vector<vector<int> > dp(n + 1, vector<int>(m + 1, 0));

    // Build the dynamic programming table
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            if (secret[i - 1] == player[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1] + 1;              // letters match
            } else {
                dp[i][j] = max(dp[i - 1][j], dp[i][j - 1]);   // skip one letter
            }
        }
    }

    // Walk back from the bottom-right corner to rebuild the match
    matched = "";
    usedInSecret.assign(n, false);
    int i = n;
    int j = m;
    while (i > 0 && j > 0) {
        if (secret[i - 1] == player[j - 1]) {
            matched += secret[i - 1];
            usedInSecret[i - 1] = true;
            i--;
            j--;
        } else if (dp[i - 1][j] >= dp[i][j - 1]) {
            i--;
        } else {
            j--;
        }
    }
    reverse(matched.begin(), matched.end());   // we collected it backwards
    return dp[n][m];
}

// "ROT" -> "R O T"
string spacedOut(const string &text) {
    string result;
    for (int i = 0; i < (int)text.length(); i++) {
        if (i > 0) {
            result += ' ';
        }
        result += text[i];
    }
    return result;
}

// Shows the code with only the matched letters: "_ _ _ R O _ _ _ T"
string scannerView(const string &secret, const vector<bool> &used) {
    string view;
    for (int i = 0; i < (int)secret.length(); i++) {
        view += used[i] ? secret[i] : '_';
    }
    return spacedOut(view);
}

// Extra hint: the letters of the code in a random order
string scrambledLetters(const string &code) {
    string letters = code;
    for (int i = (int)letters.length() - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        swap(letters[i], letters[j]);
    }
    if (letters == code && letters.length() > 1) {
        letters = letters.substr(1) + letters[0];   // still in order: rotate it
    }
    return spacedOut(letters);
}

// Small jokes for classic "hacker" guesses
void doorJoke(const string &guess) {
    if (guess == "PASSWORD") {
        cout << paint("  >> 'PASSWORD'? Really? Even aliens have standards.", MAGENTA) << "\n";
    } else if (guess == "1234" || guess == "12345" || guess == "0000") {
        cout << paint("  >> The aliens laughed so hard the door shook.", MAGENTA) << "\n";
    } else if (guess == "SUDO" || guess == "ADMIN" || guess == "ROOT") {
        cout << paint("  >> Permission denied: you are not in the alien sudoers file.", MAGENTA) << "\n";
    }
}

int level2Door() {
    // 'file' holds only the data lines of the [DOOR] section
    stringstream file;
    if (!loadSection("[DOOR]", file)) {
        return 0;
    }

    string line, secret;
    while (getline(file, line)) {
        stringstream ss(line);
        string key;
        ss >> key;
        if (toUpperCase(key) == "CODE") {
            ss >> secret;
            break;
        }
    }
    if (secret.empty()) {
        printResult(false, "Error: door code not found in [DOOR].");
        return 0;
    }
    if ((int)secret.length() > MAX_CODE) {
        secret = secret.substr(0, MAX_CODE);
    }
    secret = toUpperCase(secret);

    const int ATTEMPTS = 3;
    int required = (secret.length() + 1) / 2;    // at least half of the letters

    typeText("  The airlock is sealed with a " + paint(to_string(secret.length()) + "-letter", CYAN)
             + " code.\n", 8);
    cout << "  It opens when at least " << paint(to_string(required), YELLOW)
         << " letters match IN ORDER (gaps are allowed).\n";
    cout << "  Intel: the code starts with '" << paint(string(1, secret[0]), CYAN) << "'.\n";
    cout << "  You have 3 attempts. Every attempt you do not need = +10 bonus.\n";

    int points = 0;
    bool opened = false;
    for (int attempt = 1; attempt <= ATTEMPTS; attempt++) {
        string guess;
        while (guess.empty()) {
            string typed = toUpperCase(readLine("\n  ATTEMPT " + to_string(attempt) + "/3 > "));
            for (int i = 0; i < (int)typed.length(); i++) {
                if (typed[i] != ' ' && typed[i] != '\t') {
                    guess += typed[i];              // spaces are ignored
                }
            }
            if (guess.empty()) {
                cout << "  >> Type a code word first!\n";
            }
        }
        if ((int)guess.length() > MAX_CODE) {
            guess = guess.substr(0, MAX_CODE);
        }
        doorJoke(guess);

        string matched;
        vector<bool> used;
        int score = calculateLCS(secret, guess, matched, used);
        cout << "  Matching letters : " << paint(to_string(score), score >= required ? GREEN : YELLOW)
             << (matched.empty() ? "" : "   (" + spacedOut(matched) + ")") << "\n";
        cout << "  Code scanner     : " << paint(scannerView(secret, used), CYAN) << "\n";

        if (score >= required) {
            opened = true;
            int unused = ATTEMPTS - attempt;
            points = 10 * score + 10 * unused;
            cout << "\n" << paint("  *** ACCESS GRANTED - DOOR OPENED! ***", GREEN) << "\n";
            cout << "  " << score << " letters x 10 = " << 10 * score;
            if (unused > 0) {
                cout << "   +  " << unused << " unused attempt(s) x 10 = " << 10 * unused;
            }
            cout << "\n";
            if (guess == secret) {
                printResult(true, "FULL ACCESS: you typed the exact code!");
                awardBadge("CODE BREAKER");
            }
            break;
        }

        int needed = required - score;
        printResult(false, "ACCESS DENIED. You need " + to_string(needed)
                    + (needed == 1 ? " more matching letter." : " more matching letters."));
        if (attempt == 1) {
            hackerLine("keypad memory leaked! code letters (scrambled): " + scrambledLetters(secret));
        }
    }

    if (!opened) {
        cout << "\n" << paint("  MISSION FAILED - the door stays locked.", RED) << "\n";
        cout << "  The code was: " << paint(secret, CYAN) << "\n";
        points = 0;
    }

    printAlgoIntel({
        "LCS = Longest Common Subsequence: same letters, same order, gaps OK.",
        "Table dp[i][j] = best match of the first i code letters and",
        "the first j guess letters. Equal letters -> dp[i-1][j-1] + 1,",
        "otherwise -> max(dp[i-1][j], dp[i][j-1]).",
        "Walking back through the table finds the letters (the scanner).",
        "Time: O(n x m). Trying every subset instead would need 2^n checks."
    });
    return points;
}

/* ==================================================================
   PART 6
   ------------------------------------------------------------------
   LEVEL 3 - RESCUE MAZE                    (Breadth-First Search)
   ------------------------------------------------------------------
   Story : the crew (C) is trapped somewhere in the station maze.
   Player: walks Astro (@) with W A S D. Every step uses 1 oxygen.
   Algo  : BFS explores the maze ring by ring from A, so it finds the
           FEWEST steps to the crew. It is used to check the maze and
           to grade your walk.
   Points: oxygen left when you reach the crew (+20 for a shortest walk).
   ================================================================== */

// Direction arrays: Up, Down, Left, Right
const int rowMove[4] = {-1, 1, 0, 0};
const int colMove[4] = {0, 0, -1, 1};

/* Breadth-first search from (startRow, startCol).
   distance[r][c] = fewest steps to that cell (-1 = cannot be reached).
   parentRow/parentCol remember where each cell was reached from. */
void bfsMaze(const vector<string> &maze, int startRow, int startCol,
                    vector<vector<int> > &distance,
                    vector<vector<int> > &parentRow, vector<vector<int> > &parentCol) {
    int rows = maze.size();
    int cols = maze[0].size();
    distance.assign(rows, vector<int>(cols, -1));
    parentRow.assign(rows, vector<int>(cols, -1));
    parentCol.assign(rows, vector<int>(cols, -1));

    queue<pair<int, int> > q;       // cells waiting to be explored
    q.push(make_pair(startRow, startCol));
    distance[startRow][startCol] = 0;

    while (!q.empty()) {
        int r = q.front().first;
        int c = q.front().second;
        q.pop();
        for (int d = 0; d < 4; d++) {
            int nr = r + rowMove[d];
            int nc = c + colMove[d];
            // inside the maze, not a wall, not visited yet
            if (nr >= 0 && nr < rows && nc >= 0 && nc < cols &&
                maze[nr][nc] != '#' && distance[nr][nc] == -1) {
                distance[nr][nc] = distance[r][c] + 1;
                parentRow[nr][nc] = r;
                parentCol[nr][nc] = c;
                q.push(make_pair(nr, nc));
            }
        }
    }
}

// Draws the maze. Astro = @, footprints = +, crew = C, walls = #
void drawMaze(const vector<string> &maze, const vector<vector<bool> > &trail,
                     int astroRow, int astroCol) {
    for (int r = 0; r < (int)maze.size(); r++) {
        string out = "    ";
        for (int c = 0; c < (int)maze[r].size(); c++) {
            char ch = maze[r][c];
            if (r == astroRow && c == astroCol) {
                out += paint("@", YELLOW);
            } else if (ch == '#') {
                out += paint("#", GRAY);
            } else if (ch == 'C') {
                out += paint("C", GREEN);
            } else if (ch == 'A') {
                out += paint("A", CYAN);
            } else if (ch == '*') {
                out += paint("*", YELLOW);
            } else if (trail[r][c]) {
                out += paint("+", BLUE);
            } else {
                out += ".";
            }
        }
        cout << out << "\n";
    }
}

string oxygenBar(int oxygen, int maxOxygen) {
    const int WIDTH = 20;
    int filled = (maxOxygen > 0) ? (oxygen * WIDTH + maxOxygen - 1) / maxOxygen : 0;
    if (filled > WIDTH) {
        filled = WIDTH;
    }
    string bar = "[" + string(filled, '#') + string(WIDTH - filled, '-') + "]";
    return paint(bar, oxygen * 4 <= maxOxygen ? RED : GREEN) + " "
           + to_string(oxygen) + "/" + to_string(maxOxygen);
}

// Shows the BFS shortest path with * (the "Maze path" extra feature)
void showShortestPath(vector<string> maze, int startRow, int startCol, int endRow, int endCol,
                             const vector<vector<int> > &parentRow, const vector<vector<int> > &parentCol) {
    int r = endRow;
    int c = endCol;
    while (!(r == startRow && c == startCol)) {
        if (maze[r][c] != 'C') {
            maze[r][c] = '*';
        }
        int pr = parentRow[r][c];
        int pc = parentCol[r][c];
        r = pr;
        c = pc;
    }
    vector<vector<bool> > noTrail(maze.size(), vector<bool>(maze[0].size(), false));
    drawMaze(maze, noTrail, -1, -1);
}

int level3Maze() {
    // 'file' holds only the data lines of the [MAZE] section
    stringstream file;
    if (!loadSection("[MAZE]", file)) {
        return 0;
    }

    int rows = 0, cols = 0, oxygen = 0;
    string word;
    file >> word >> rows;
    file >> word >> cols;
    file >> word >> oxygen;
    if (!file || rows <= 0 || rows > MAX_MAZE || cols <= 0 || cols > MAX_MAZE) {
        printResult(false, "Error: invalid maze size in [MAZE].");
        return 0;
    }

    vector<string> maze(rows);
    for (int i = 0; i < rows; i++) {
        file >> maze[i];
        if ((int)maze[i].length() != cols) {
            printResult(false, "Error: maze row " + to_string(i + 1) + " does not have " + to_string(cols) + " cells.");
            return 0;
        }
    }

    // Find the start (A) and the crew (C)
    int startRow = -1, startCol = -1, endRow = -1, endCol = -1;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (maze[i][j] == 'A') {
                startRow = i;
                startCol = j;
            }
            if (maze[i][j] == 'C') {
                endRow = i;
                endCol = j;
            }
        }
    }
    if (startRow == -1 || endRow == -1) {
        printResult(false, "Error: the maze needs a start A and a crew C.");
        return 0;
    }

    // --- The Mission Computer checks the maze with BFS first ---
    typeText("  The crew is trapped in a " + to_string(rows) + "x" + to_string(cols)
             + " maze. Oxygen tank: " + paint(to_string(oxygen) + " steps", YELLOW) + ".\n", 8);
    hackerLine("running BFS from the airlock to locate the crew ...");
    vector<vector<int> > distance, parentRow, parentCol;
    bfsMaze(maze, startRow, startCol, distance, parentRow, parentCol);
    int shortest = distance[endRow][endCol];

    if (shortest == -1) {
        vector<vector<bool> > noTrail(rows, vector<bool>(cols, false));
        drawMaze(maze, noTrail, -1, -1);
        printResult(false, "No path reaches the crew! The walls block every way.");
        cout << paint("  MISSION FAILED - 0 points (the mission continues).", RED) << "\n";
        return 0;
    }
    if (shortest > oxygen) {
        printResult(false, "Not enough oxygen! Even the shortest path needs " + to_string(shortest)
                    + " steps, but Astro has only " + to_string(oxygen) + ".");
        cout << paint("  MISSION FAILED - 0 points (the mission continues).", RED) << "\n";
        return 0;
    }
    hackerLine("crew located. the shortest path is " + to_string(shortest) + " steps. good luck.");

    // --- The player walks ---
    int astroRow = startRow, astroCol = startCol;
    int oxygenLeft = oxygen;
    int steps = 0;
    vector<vector<bool> > trail(rows, vector<bool>(cols, false));
    bool rescued = false;
    bool gaveUp = false;

    while (!rescued && oxygenLeft > 0) {
        cout << "\n  OXYGEN " << oxygenBar(oxygenLeft, oxygen)
             << "    STEPS: " << steps << "\n";
        drawMaze(maze, trail, astroRow, astroCol);
        string moves = toUpperCase(readLine("  Move: W=up A=left S=down D=right (e.g. DDS), Q = give up > "));
        if (moves == "Q") {
            gaveUp = true;
            break;
        }

        for (int i = 0; i < (int)moves.length(); i++) {
            char m = moves[i];
            if (m == ' ') {
                continue;
            }
            int d = -1;
            if (m == 'W') d = 0;
            if (m == 'S') d = 1;
            if (m == 'A') d = 2;
            if (m == 'D') d = 3;
            if (d == -1) {
                cout << paint(string("  >> Unknown move '") + m + "'. Use W, A, S or D.", RED) << "\n";
                break;
            }
            int nr = astroRow + rowMove[d];
            int nc = astroCol + colMove[d];
            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols || maze[nr][nc] == '#') {
                cout << paint("  BONK! A wall blocks the way. (Your other moves were cancelled.)", RED) << "\n";
                break;
            }
            trail[astroRow][astroCol] = true;      // leave a footprint
            astroRow = nr;
            astroCol = nc;
            steps++;
            oxygenLeft--;
            if (astroRow == endRow && astroCol == endCol) {
                rescued = true;
                break;
            }
            if (oxygenLeft == 0) {
                break;
            }
        }
    }

    int points = 0;
    cout << "\n";
    if (rescued) {
        cout << paint("  *** CREW RESCUED! ***", GREEN) << "\n";
        cout << "  Steps: " << steps << "    Oxygen left: " << oxygenLeft << "\n";
        points = oxygenLeft;
        if (steps == shortest) {
            printResult(true, "PERFECT PATH! As short as BFS. +" + to_string(PERFECT_BONUS) + " bonus");
            points += PERFECT_BONUS;
            awardBadge("MAZE RUNNER");
        } else {
            printResult(false, "BFS found a path " + to_string(steps - shortest) + " step(s) shorter.");
        }
    } else if (gaveUp) {
        printResult(false, "Mission aborted. The rescue drones bring the crew out: 0 points.");
    } else {
        printResult(false, "OUT OF OXYGEN! The rescue drones pull everyone out: 0 points.");
    }

    cout << "\n  " << paint("Rescue drones (BFS) shortest path - " + to_string(shortest) + " steps:", CYAN) << "\n";
    showShortestPath(maze, startRow, startCol, endRow, endCol, parentRow, parentCol);

    printAlgoIntel({
        "BFS explores in rings: every cell 1 step away, then 2 steps, ...",
        "It uses a QUEUE (first in, first out), so the first time it",
        "reaches the crew is guaranteed to be the fewest steps.",
        "Each cell remembers its parent, so the * path can be traced back.",
        "DFS also finds A path, but often a much longer one.",
        "Time: O(rows x cols)."
    });
    return points;
}

/* ==================================================================
   PART 7
   ------------------------------------------------------------------
   LEVEL 4 - CARGO BAY               (Fractional Knapsack, greedy)
   ------------------------------------------------------------------
   Story : load valuable space materials before flying home.
   Player: picks materials and how many kg to load. A material may be
           loaded only partly (for example 2.5 kg of it).
   Algo  : the Mission Computer sorts materials by coins per kg with
           merge sort and takes the richest first (greedy). For the
           fractional knapsack this greedy rule is always the best.
   Points: coins you loaded (+20 if you matched the best total).
   ================================================================== */

struct Cargo {
    string name;
    double weight;
    double value;
    double ratio;      // coins per kg
};

// Merges two sorted halves, highest coins-per-kg first (stable)
void mergeCargo(vector<Cargo> &items, int left, int mid, int right) {
    vector<Cargo> leftPart(items.begin() + left, items.begin() + mid + 1);
    vector<Cargo> rightPart(items.begin() + mid + 1, items.begin() + right + 1);
    int i = 0, j = 0, k = left;
    while (i < (int)leftPart.size() && j < (int)rightPart.size()) {
        if (leftPart[i].ratio >= rightPart[j].ratio) {
            items[k++] = leftPart[i++];
        } else {
            items[k++] = rightPart[j++];
        }
    }
    while (i < (int)leftPart.size()) {
        items[k++] = leftPart[i++];
    }
    while (j < (int)rightPart.size()) {
        items[k++] = rightPart[j++];
    }
}

// Merge sort: O(n log n)
void mergeSortCargo(vector<Cargo> &items, int left, int right) {
    if (left >= right) {
        return;
    }
    int mid = left + (right - left) / 2;
    mergeSortCargo(items, left, mid);
    mergeSortCargo(items, mid + 1, right);
    mergeCargo(items, left, mid, right);
}

/* The Mission Computer's greedy packing.
   Returns the best total and fills 'plan' with one text line per material. */
double bestCargo(vector<Cargo> items, double capacity, vector<string> &plan) {
    if (items.size() > 1) {
        mergeSortCargo(items, 0, items.size() - 1);
    }
    double spaceLeft = capacity;
    double total = 0.0;
    for (int i = 0; i < (int)items.size(); i++) {
        if (items[i].weight <= 0) {                 // weighs nothing: always fits
            total += items[i].value;
            plan.push_back(padRight(items[i].name, 16) + padRight("0 kg", 10)
                           + padRight("(weighs nothing)", 22) + formatNumber(items[i].value) + " coins");
            continue;
        }
        if (spaceLeft <= 1e-9) {
            break;                                  // the bay is full
        }
        double kg = min(items[i].weight, spaceLeft);
        // multiply first, then divide: 90 * 7 / 10 = 63 exactly (90 * 0.7 = 62.999...)
        double coins = items[i].value * kg / items[i].weight;
        total += coins;
        spaceLeft -= kg;
        plan.push_back(padRight(items[i].name, 16) + padRight(formatNumber(kg) + " kg", 10)
                       + padRight("(" + formatNumber(items[i].ratio) + " coins/kg)", 22)
                       + formatNumber(coins) + " coins");
    }
    return total;
}

void printCargoTable(const vector<Cargo> &items, const vector<double> &loaded) {
    cout << paint("   #   MATERIAL         WEIGHT     VALUE        LOADED", CYAN) << "\n";
    for (int i = 0; i < (int)items.size(); i++) {
        string loadedText = formatNumber(loaded[i]) + " kg";
        if (items[i].weight <= 0) {
            loadedText = (loaded[i] > 0.5) ? "TAKEN" : "0 kg";   // weightless material
        }
        bool full = loaded[i] >= items[i].weight - 1e-9 && items[i].weight > 0;
        cout << "   " << padRight(to_string(i + 1), 4) << padRight(items[i].name, 17)
             << padRight(formatNumber(items[i].weight) + " kg", 11)
             << padRight(formatNumber(items[i].value) + " coins", 13)
             << paint(loadedText + (full && loaded[i] > 0 ? "  FULL" : ""), loaded[i] > 0 ? GREEN : GRAY) << "\n";
    }
}

// Asks how many kg to load. ENTER loads as much as possible.
double askKg(const string &name, double maxKg) {
    while (true) {
        string text = readLine("  How many kg of " + name + "? (ENTER = " + formatNumber(maxKg) + ") > ");
        if (text.empty()) {
            return maxKg;
        }
        string upper = toUpperCase(text);
        if (upper.length() > 2 && upper.substr(upper.length() - 2) == "KG") {
            text = trimLine(text.substr(0, text.length() - 2));    // "4kg" -> "4"
        }
        stringstream ss(text);
        double kg;
        string extra;
        if (ss >> kg && !(ss >> extra) && kg > 0 && kg <= maxKg + 1e-9) {
            return min(kg, maxKg);
        }
        cout << paint("  >> Type a number above 0 and at most " + formatNumber(maxKg) + ".", RED) << "\n";
    }
}

int level4Cargo() {
    // 'file' holds only the data lines of the [CARGO] section
    stringstream file;
    if (!loadSection("[CARGO]", file)) {
        return 0;
    }

    string word;
    double capacity = 0;
    int itemCount = 0;
    file >> word >> capacity;
    file >> word >> itemCount;
    if (!file || capacity < 0 || itemCount < 0 || itemCount > MAX_ITEMS) {
        printResult(false, "Error: invalid capacity or number of items in [CARGO].");
        return 0;
    }

    vector<Cargo> items(itemCount);
    for (int i = 0; i < itemCount; i++) {
        file >> items[i].name >> items[i].weight >> items[i].value;
        if (!file || items[i].weight < 0 || items[i].value < 0) {
            printResult(false, "Error: invalid cargo line " + to_string(i + 1) + " in [CARGO].");
            return 0;
        }
        items[i].ratio = (items[i].weight > 0) ? items[i].value / items[i].weight : INF;
    }

    typeText("  The cargo bay holds " + paint(formatNumber(capacity) + " kg", YELLOW)
             + ". Load the most valuable cargo you can.\n", 8);
    cout << "  You may load PART of a material (for example 2.5 kg).\n";

    // --- The player loads the bay ---
    vector<double> loaded(itemCount, 0.0);
    double spaceLeft = capacity;
    double myTotal = 0.0;
    bool showTable = true;

    while (spaceLeft > 1e-9 && itemCount > 0) {
        if (showTable || itemCount <= 20) {
            cout << "\n";
            printCargoTable(items, loaded);
            showTable = false;
        }
        cout << "  " << paint("SPACE LEFT: " + formatNumber(spaceLeft) + " kg", YELLOW)
             << "    " << paint("CARGO VALUE: " + formatNumber(myTotal) + " coins", GREEN) << "\n";
        string text = toUpperCase(readLine("  Load material [1-" + to_string(itemCount)
                                           + "], L = list, 0 = launch now > "));
        if (text == "L") {
            showTable = true;
            continue;
        }
        stringstream ss(text);
        int pick;
        string extra;
        if (!(ss >> pick) || (ss >> extra) || pick < 0 || pick > itemCount) {
            cout << paint("  >> Type a material number, L or 0.", RED) << "\n";
            continue;
        }
        if (pick == 0) {
            break;
        }

        Cargo &item = items[pick - 1];
        double remaining = item.weight - loaded[pick - 1];
        if (item.weight <= 0) {                     // weighs nothing: take it all
            if (loaded[pick - 1] < 0.5) {
                loaded[pick - 1] = 1;               // marker: taken
                myTotal += item.value;
                printResult(true, item.name + " weighs nothing. Loaded! (+" + formatNumber(item.value) + " coins)");
            } else {
                cout << "  >> Already loaded.\n";
            }
            continue;
        }
        if (remaining <= 1e-9) {
            cout << "  >> " << item.name << " is already fully loaded.\n";
            continue;
        }

        double kg = askKg(item.name, min(remaining, spaceLeft));
        double coins = item.value * kg / item.weight;
        loaded[pick - 1] += kg;
        spaceLeft -= kg;
        myTotal += coins;
        printResult(true, "Loaded " + formatNumber(kg) + " kg of " + item.name
                    + "  (+" + formatNumber(coins) + " coins)");
    }
    if (spaceLeft <= 1e-9) {
        cout << paint("  The cargo bay is FULL!", YELLOW) << "\n";
    }

    // --- The Mission Computer's answer ---
    vector<string> plan;
    double best = bestCargo(items, capacity, plan);
    cout << "\n  " << paint("Mission Computer (greedy: best coins per kg first):", CYAN) << "\n";
    for (int i = 0; i < (int)plan.size(); i++) {
        cout << "    " << plan[i] << "\n";
    }
    cout << "    Best total = " << paint(formatNumber(best) + " coins", CYAN) << "\n\n";

    // +0.000000001 protects against tiny rounding errors such as 175.9999999
    int points = (int)(myTotal + 1e-9);
    cout << "  You loaded " << formatNumber(myTotal) << " coins of cargo.\n";
    if (myTotal >= best - 1e-6 && best > 0) {
        printResult(true, "PERFECT CARGO! You matched the Mission Computer. +" + to_string(PERFECT_BONUS) + " bonus");
        points += PERFECT_BONUS;
        awardBadge("CARGO MASTER");
    } else if (best > 0) {
        printResult(false, "The best packing earns " + formatNumber(best - myTotal) + " more coins.");
    }

    printAlgoIntel({
        "Fractional knapsack: you may take PART of a material.",
        "Greedy rule: sort by coins per kg (merge sort), richest first.",
        "When the next one does not fit, take just the part that fills the bay.",
        "Taking the most valuable first or the lightest first can lose coins.",
        "Time: O(n log n) because of the sort."
    });
    return points;
}

/* ==================================================================
   PART 8
   ------------------------------------------------------------------
   LEVEL 5 - SIGNAL HOME                           (Huffman Coding)
   ------------------------------------------------------------------
   Story : send the rescue message to Earth with as few bits as possible.
   Algo  : Huffman coding gives SHORT codes to frequent characters and
           LONG codes to rare ones. It keeps joining the two least
           frequent nodes into a tree; left = 0, right = 1.
   Player: Earth sends one word back in Huffman bits. Decode it with
           the code table to prove the signal works.
   Points: bits saved by compression (+30 decoded on the first try,
           +15 on the second try).
   ================================================================== */

// One node of the Huffman tree (leaves hold a character)
struct HuffNode {
    char ch;
    int freq;
    int left;      // index of the left child  (bit 0), -1 = none
    int right;     // index of the right child (bit 1), -1 = none
};

vector<HuffNode> tree;     // every node of the current tree
vector<int> waiting;       // simple min-priority queue of node indices

// Finds, removes and returns the waiting node with the smallest frequency
int extractMin() {
    int minPos = 0;
    for (int i = 1; i < (int)waiting.size(); i++) {
        if (tree[waiting[i]].freq < tree[waiting[minPos]].freq) {
            minPos = i;
        }
    }
    int minNode = waiting[minPos];
    waiting[minPos] = waiting[waiting.size() - 1];   // fill the gap with the last one
    waiting.pop_back();
    return minNode;
}

// Builds the Huffman tree for 'message' and returns the index of the root
int buildHuffmanTree(const string &message) {
    tree.clear();
    waiting.clear();

    int count[256] = {0};                 // how often each character appears
    for (int i = 0; i < (int)message.length(); i++) {
        count[(unsigned char)message[i]]++;
    }
    for (int code = 0; code < 256; code++) {
        if (count[code] > 0) {
            HuffNode leaf = {(char)code, count[code], -1, -1};
            tree.push_back(leaf);
            waiting.push_back(tree.size() - 1);
        }
    }

    if (waiting.size() == 1) {            // only one kind of character
        return extractMin();
    }
    // Join the two smallest nodes until only the root is left
    while (waiting.size() > 1) {
        int x = extractMin();             // smallest frequency    -> bit 0
        int y = extractMin();             // second smallest       -> bit 1
        HuffNode parent = {'\0', tree[x].freq + tree[y].freq, x, y};
        tree.push_back(parent);
        waiting.push_back(tree.size() - 1);
    }
    return waiting[0];
}

/* Walks from the root to every leaf. The path (0 = left, 1 = right)
   is that character's code. 'leaves' keeps the leaves in table order. */
void buildCodes(int node, const string &path, string codes[256], vector<int> &leaves) {
    if (tree[node].left == -1 && tree[node].right == -1) {
        codes[(unsigned char)tree[node].ch] = path.empty() ? "0" : path;   // 1 character -> "0"
        leaves.push_back(node);
        return;
    }
    if (tree[node].left != -1) {
        buildCodes(tree[node].left, path + "0", codes, leaves);
    }
    if (tree[node].right != -1) {
        buildCodes(tree[node].right, path + "1", codes, leaves);
    }
}

string charLabel(char ch) {
    if (ch == ' ') {
        return "[SPACE]";
    }
    return string("'") + ch + "'";
}

// Reads "TEXT ..." from the [MESSAGE] section ("" if missing)
string readMessage() {
    stringstream file;
    if (!loadSection("[MESSAGE]", file)) {
        return "";
    }
    string line;
    while (getline(file, line)) {
        if (line.length() > 5 && toUpperCase(line.substr(0, 5)) == "TEXT ") {
            return line.substr(5);        // keeps the spaces inside the message
        }
    }
    printResult(false, "Error: no TEXT line in [MESSAGE].");
    return "";
}

// Picks a word of 3 to 8 characters for the decode challenge
string pickChallengeWord(const string &message) {
    vector<string> allWords, goodWords;
    stringstream ss(message);
    string w;
    while (ss >> w) {
        allWords.push_back(w);
        if (w.length() >= 3 && w.length() <= 8) {
            goodWords.push_back(w);
        }
    }
    if (!goodWords.empty()) {
        return goodWords[rand() % goodWords.size()];
    }
    w = allWords[rand() % allWords.size()];
    if (w.length() > 8) {
        w = w.substr(0, 6);
    }
    return w;
}

int level5Signal() {
    string message = readMessage();
    if (message.empty()) {
        return 0;
    }

    int root = buildHuffmanTree(message);
    string codes[256];
    vector<int> leaves;
    buildCodes(root, "", codes, leaves);

    typeText("  Message for Earth: \"" + paint(message, CYAN) + "\"\n", 4);
    cout << "  " << message.length() << " characters, " << leaves.size() << " different ones.\n";
    hackerLine("building the Huffman tree: joining the two rarest nodes again and again ...");

    cout << "\n" << paint("  HUFFMAN CODE TABLE", CYAN) << "\n";
    for (int i = 0; i < (int)leaves.size(); i++) {
        const HuffNode &leaf = tree[leaves[i]];
        cout << "    " << padRight(charLabel(leaf.ch), 9) << " : "
             << paint(padRight(codes[(unsigned char)leaf.ch], 12), YELLOW)
             << paint("(appears " + to_string(leaf.freq) + "x)", GRAY) << "\n";
    }

    // Original size (8 bits per character) vs compressed size
    int originalBits = message.length() * 8;
    int compressedBits = 0;
    for (int i = 0; i < (int)message.length(); i++) {
        compressedBits += codes[(unsigned char)message[i]].length();
    }
    int bitsSaved = originalBits - compressedBits;
    if (bitsSaved < 0) {
        bitsSaved = 0;
    }
    cout << "\n  Original size   = " << originalBits << " bits (8 bits per character)\n";
    cout << "  Compressed size = " << paint(to_string(compressedBits) + " bits", GREEN) << "\n";
    cout << "  Bits saved      = " << paint(to_string(bitsSaved), YELLOW) << "  -> " << bitsSaved << " points\n";

    // --- Decode challenge (the player's part) ---
    string word = pickChallengeWord(message);
    string bits;
    for (int i = 0; i < (int)word.length(); i++) {
        bits += codes[(unsigned char)word[i]];
    }
    cout << "\n" << paint("  >> SIGNAL CHECK", MAGENTA)
         << ": Earth sent one word back to test your decoder.\n";
    cout << "     Bits: " << paint(bits, CYAN) << "\n";
    cout << "     Read bits until they match a code from the table, write that\n"
         << "     character, then start again. (No code is the start of another.)\n";

    int bonus = 0;
    for (int tryNumber = 1; tryNumber <= 2; tryNumber++) {
        string answer = toUpperCase(readLine("  Decoded word (try " + to_string(tryNumber) + "/2) > "));
        if (answer == toUpperCase(word)) {
            bonus = (tryNumber == 1) ? 30 : 15;
            printResult(true, "SIGNAL VERIFIED! +" + to_string(bonus) + " bonus");
            if (tryNumber == 1) {
                awardBadge("SIGNAL DECODER");
            }
            break;
        }
        printResult(false, "Earth did not understand that.");
    }
    if (bonus == 0) {
        cout << "  The word was: ";
        for (int i = 0; i < (int)word.length(); i++) {
            cout << paint(codes[(unsigned char)word[i]], YELLOW) << "=" << word[i] << "  ";
        }
        cout << "-> " << paint(word, CYAN) << "\n";
    }

    int points = bitsSaved + bonus;
    printAlgoIntel({
        "Huffman: count each character, then keep joining the two rarest",
        "nodes into one parent until a single tree is left.",
        "Left = 0, right = 1. Frequent characters end up near the top,",
        "so they get SHORT codes. Rare characters get longer codes.",
        "No code is the start of another code, so decoding is never confused.",
        "Time: O(k log k) for k different characters."
    });
    return points;
}

/* Extra feature (Decode): encodes the whole message into 0s and 1s,
   then walks the tree to turn the bits back into the message. */
void huffmanDecodeDemo() {
    string message = readMessage();
    if (message.empty()) {
        return;
    }
    int root = buildHuffmanTree(message);
    string codes[256];
    vector<int> leaves;
    buildCodes(root, "", codes, leaves);

    string encoded;
    for (int i = 0; i < (int)message.length(); i++) {
        encoded += codes[(unsigned char)message[i]];
    }

    // Decode: 0 = go left, 1 = go right, a leaf = one character found
    string decoded;
    int node = root;
    for (int i = 0; i < (int)encoded.length(); i++) {
        if (leaves.size() == 1) {         // only one kind of character
            decoded += tree[root].ch;
            continue;
        }
        node = (encoded[i] == '0') ? tree[node].left : tree[node].right;
        if (tree[node].left == -1 && tree[node].right == -1) {
            decoded += tree[node].ch;
            node = root;                  // back to the top for the next character
        }
    }

    cout << "\n" << paint("  --- EXTRA: HUFFMAN ENCODE + DECODE (LEVEL 5) ---", MAGENTA) << "\n";
    cout << "  Original message : " << message << "\n";
    cout << "  Encoded bits     : " << paint(encoded, YELLOW) << "\n";
    cout << "  Decoded message  : " << decoded << "\n";
    cout << "  Bits sent        : " << encoded.length() << " (instead of " << message.length() * 8 << ")\n";
    printResult(decoded == message, decoded == message ? "Check: the decoded message matches the original."
                                                       : "Check: the decoded message does NOT match!");
}

/* ==================================================================
   PART 9
   ------------------------------------------------------------------
   LEVEL 6 - NETWORK REBUILD          (Kruskal's MST + Disjoint Sets)
   ------------------------------------------------------------------
   Story : the station network is fried. Reconnect every station.
   Player: chooses which links to build. A link that joins two stations
           that are already connected would make a loop and is refused.
   Algo  : Kruskal sorts the links by cost (merge sort) and always takes
           the cheapest link that joins two different groups. Groups are
           tracked with a Disjoint Set Union (find + union).
   Points: budget - money spent (+20 if you built the cheapest network).
   ================================================================== */

struct Link {
    string fromName;
    string toName;
    int u;
    int v;
    int cost;
};

// Merges two sorted halves, cheapest link first (stable)
void mergeLinks(vector<Link> &links, int left, int mid, int right) {
    vector<Link> leftPart(links.begin() + left, links.begin() + mid + 1);
    vector<Link> rightPart(links.begin() + mid + 1, links.begin() + right + 1);
    int i = 0, j = 0, k = left;
    while (i < (int)leftPart.size() && j < (int)rightPart.size()) {
        if (leftPart[i].cost <= rightPart[j].cost) {
            links[k++] = leftPart[i++];
        } else {
            links[k++] = rightPart[j++];
        }
    }
    while (i < (int)leftPart.size()) {
        links[k++] = leftPart[i++];
    }
    while (j < (int)rightPart.size()) {
        links[k++] = rightPart[j++];
    }
}

void mergeSortLinks(vector<Link> &links, int left, int right) {
    if (left >= right) {
        return;
    }
    int mid = left + (right - left) / 2;
    mergeSortLinks(links, left, mid);
    mergeSortLinks(links, mid + 1, right);
    mergeLinks(links, left, mid, right);
}

// Disjoint Set: finds the leader of x's group (with path compression)
int findSet(int x, vector<int> &parent) {
    while (parent[x] != x) {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

// Joins the groups of a and b (union by rank). False if already joined.
bool uniteSets(int a, int b, vector<int> &parent, vector<int> &rankValue) {
    a = findSet(a, parent);
    b = findSet(b, parent);
    if (a == b) {
        return false;
    }
    if (rankValue[a] < rankValue[b]) {
        int temp = a;
        a = b;
        b = temp;
    }
    parent[b] = a;
    if (rankValue[a] == rankValue[b]) {
        rankValue[a]++;
    }
    return true;
}

/* Kruskal's algorithm. Returns the total cost of the cheapest network,
   or -1 if some stations can never be connected. */
int kruskal(int stationCount, vector<Link> links, vector<Link> &chosen) {
    if (links.size() > 1) {
        mergeSortLinks(links, 0, links.size() - 1);       // step 1: sort by cost
    }
    vector<int> parent(stationCount), rankValue(stationCount, 0);
    for (int i = 0; i < stationCount; i++) {
        parent[i] = i;                                    // every station alone
    }
    int total = 0;
    for (int i = 0; i < (int)links.size() && (int)chosen.size() < stationCount - 1; i++) {
        if (uniteSets(links[i].u, links[i].v, parent, rankValue)) {   // step 2
            chosen.push_back(links[i]);
            total += links[i].cost;
        }
    }
    if ((int)chosen.size() != stationCount - 1) {
        return -1;
    }
    return total;
}

int stationIndex(const string &name, const vector<string> &stations) {
    for (int i = 0; i < (int)stations.size(); i++) {
        if (stations[i] == name) {
            return i;
        }
    }
    return -1;
}

// "{Alpha Beta} {Gamma} ..." - shows which stations are already connected
string groupsText(vector<int> &parent, const vector<string> &stations) {
    int n = stations.size();
    vector<int> groupOf(n, -1);
    vector<vector<int> > groups;
    for (int i = 0; i < n; i++) {
        int leader = findSet(i, parent);
        if (groupOf[leader] == -1) {
            groupOf[leader] = groups.size();
            groups.push_back(vector<int>());
        }
        groups[groupOf[leader]].push_back(i);
    }
    string text;
    int shown = 0;
    for (int g = 0; g < (int)groups.size() && shown < 8; g++, shown++) {
        text += "{";
        for (int k = 0; k < (int)groups[g].size() && k < 6; k++) {
            text += (k > 0 ? " " : "") + stations[groups[g][k]];
        }
        if (groups[g].size() > 6) {
            text += " +" + to_string(groups[g].size() - 6);
        }
        text += "} ";
    }
    if ((int)groups.size() > shown) {
        text += "... (" + to_string(groups.size()) + " groups)";
    }
    return text;
}

void printLinkTable(const vector<Link> &links, const vector<bool> &built, vector<int> &parent) {
    cout << paint("   #     LINK                              COST", CYAN) << "\n";
    for (int i = 0; i < (int)links.size(); i++) {
        string status;
        string color = WHITE;
        if (built[i]) {
            status = "BUILT";
            color = GREEN;
        } else if (findSet(links[i].u, parent) == findSet(links[i].v, parent)) {
            status = "loop";
            color = GRAY;
        }
        cout << "   " << padRight(to_string(i + 1), 6)
             << paint(padRight(links[i].fromName + " - " + links[i].toName, 32)
                      + padRight(to_string(links[i].cost), 7) + status, color) << "\n";
    }
}

int level6Network() {
    // 'file' holds only the data lines of the [NETWORK] section
    stringstream file;
    if (!loadSection("[NETWORK]", file)) {
        return 0;
    }

    string word;
    int budget = 0, stationCount = 0, linkCount = 0;
    file >> word >> budget;
    file >> word >> stationCount;
    if (!file || stationCount <= 0 || stationCount > MAX_STATIONS) {
        printResult(false, "Error: invalid station count in [NETWORK].");
        return 0;
    }
    vector<string> stations(stationCount);
    for (int i = 0; i < stationCount; i++) {
        file >> stations[i];
    }
    file >> word >> linkCount;
    if (!file || linkCount < 0 || linkCount > MAX_LINKS) {
        printResult(false, "Error: invalid link count in [NETWORK].");
        return 0;
    }

    vector<Link> links(linkCount);
    for (int i = 0; i < linkCount; i++) {
        file >> links[i].fromName >> links[i].toName >> links[i].cost;
        if (!file) {
            printResult(false, "Error: invalid network link data in [NETWORK].");
            return 0;
        }
        links[i].u = stationIndex(links[i].fromName, stations);
        links[i].v = stationIndex(links[i].toName, stations);
        if (links[i].u == -1 || links[i].v == -1) {
            printResult(false, "Error: unknown station name in link " + to_string(i + 1) + ".");
            return 0;
        }
    }

    typeText("  Reconnect all " + paint(to_string(stationCount) + " stations", CYAN) + ". Budget: "
             + paint(to_string(budget) + " credits", YELLOW) + ".\n", 8);

    // --- The Mission Computer checks the network first ---
    hackerLine("running Kruskal to price the cheapest possible network ...");
    vector<Link> best;
    int bestCost = kruskal(stationCount, links, best);
    if (bestCost == -1) {
        printResult(false, "The network is disconnected. Some stations can never be reached.");
        cout << paint("  0 points (the mission continues).", RED) << "\n";
        return 0;
    }
    if (bestCost > budget) {
        printResult(false, "Not enough budget: even the cheapest network costs " + to_string(bestCost)
                    + ", the budget is " + to_string(budget) + ".");
        cout << paint("  0 points (the mission continues).", RED) << "\n";
        return 0;
    }
    hackerLine("the cheapest network costs " + to_string(bestCost) + " credits. can you match it?");
    cout << "  You need exactly " << stationCount - 1 << " links. Links marked 'loop' would join\n"
         << "  stations that are already connected - they are refused.\n";

    // --- The player builds the network ---
    vector<bool> built(linkCount, false);
    vector<int> parent(stationCount), rankValue(stationCount, 0);
    for (int i = 0; i < stationCount; i++) {
        parent[i] = i;
    }
    int spent = 0;
    int builtCount = 0;
    bool showTable = true;

    while (builtCount < stationCount - 1) {
        if (showTable || linkCount <= 20) {
            cout << "\n";
            printLinkTable(links, built, parent);
            showTable = false;
        }
        cout << "  " << paint("SPENT: " + to_string(spent) + "/" + to_string(budget), YELLOW)
             << "    " << paint("LINKS: " + to_string(builtCount) + "/" + to_string(stationCount - 1), GREEN) << "\n";
        cout << "  " << paint("Groups: " + groupsText(parent, stations), GRAY) << "\n";

        string text = toUpperCase(readLine("  Build link [1-" + to_string(linkCount) + "], L = list > "));
        if (text == "L") {
            showTable = true;
            continue;
        }
        stringstream ss(text);
        int pick;
        string extra;
        if (!(ss >> pick) || (ss >> extra) || pick < 1 || pick > linkCount) {
            cout << paint("  >> Type a link number from the table (or L).", RED) << "\n";
            continue;
        }
        Link &link = links[pick - 1];
        if (built[pick - 1]) {
            cout << "  >> That link is already built.\n";
            continue;
        }
        if (!uniteSets(link.u, link.v, parent, rankValue)) {
            printResult(false, "LOOP ALERT: " + link.fromName + " and " + link.toName
                        + " are already connected. Engineers refuse to waste credits!");
            continue;
        }
        built[pick - 1] = true;
        spent += link.cost;
        builtCount++;
        printResult(true, "Built " + link.fromName + " - " + link.toName + " for " + to_string(link.cost) + " credits.");
    }

    cout << "\n" << paint("  *** ALL STATIONS ONLINE ***", GREEN) << "\n";
    cout << "  You spent " << spent << " of " << budget << " credits.\n";

    cout << "\n  " << paint("Mission Computer (Kruskal) cheapest network:", CYAN) << "\n";
    for (int i = 0; i < (int)best.size(); i++) {
        cout << "    " << padRight(best[i].fromName + " - " + best[i].toName, 30) << best[i].cost << "\n";
    }
    cout << "    Total = " << paint(to_string(bestCost), CYAN) << "\n\n";

    int points = 0;
    if (spent > budget) {
        printResult(false, "OVER BUDGET! 0 points.");
    } else {
        points = budget - spent;
        if (spent == bestCost) {
            printResult(true, "PERFECT NETWORK! As cheap as Kruskal. +" + to_string(PERFECT_BONUS) + " bonus");
            points += PERFECT_BONUS;
            awardBadge("NETWORK ARCHITECT");
        } else {
            printResult(false, "Kruskal's network is " + to_string(spent - bestCost) + " credits cheaper.");
        }
    }

    printAlgoIntel({
        "Kruskal: sort the links by cost (merge sort), cheapest first.",
        "Take a link only if it joins two DIFFERENT groups (no loops).",
        "Groups are tracked with Disjoint Sets: find(x) gives the group",
        "leader, union(a, b) joins two groups (path compression + rank).",
        "N stations always need exactly N - 1 links (a spanning tree).",
        "Time: O(E log E) because of the sort."
    });
    return points;
}

/* ==================================================================
   PART 10
   ------------------------------------------------------------------
   LEVEL 7 - FIREWALL HACK                     (Binary Search)  NEW
   ------------------------------------------------------------------
   Story : the station's main computer is locked by an alien firewall.
           Find the secret access port to unlock the launch controls.
   Player: guesses a number. The firewall leaks a clue: HIGHER or LOWER.
   Algo  : binary search always tries the MIDDLE of the numbers that
           are still possible, so every clue throws away half of them.
           1000 numbers need at most 10 guesses.
   Points: 100 if you need no more guesses than binary search would,
           -20 for every extra guess. 0 if the firewall locks you out.
   World file (optional):   [FIREWALL]
                            LOW 1
                            HIGH 1000
                            SECRET 737   <- optional, random if missing
   ================================================================== */

// Worst case for binary search on 'size' numbers (= floor(log2(size)) + 1)
int binarySearchMaxGuesses(long long size) {
    int guesses = 0;
    while (size > 0) {
        guesses++;
        size = size / 2;
    }
    return guesses;
}

// A bar that shows which part of the range is still possible: ....####....
string rangeBar(long long low, long long high, long long lo, long long hi) {
    long long size = high - low + 1;
    int width = (size < 40) ? (int)size : 40;
    string bar;
    for (int i = 0; i < width; i++) {
        long long cellStart = low + size * i / width;
        long long cellEnd = low + size * (i + 1) / width - 1;
        bool possible = !(cellEnd < lo || cellStart > hi);
        bar += possible ? paint("#", GREEN) : paint(".", GRAY);
    }
    return "[" + bar + "]";
}

// A random number from low to high (two rand() calls, so big ranges work on Windows too)
int randomBetween(int low, int high) {
    long long size = (long long)high - low + 1;
    long long r = (long long)rand() * ((long long)RAND_MAX + 1) + rand();
    return (int)(low + r % size);
}

int level7Firewall() {
    int low = 1, high = 1000, secret = 0;
    bool secretGiven = false;

    stringstream file;
    if (loadSection("[FIREWALL]", file, false)) {
        string line;
        while (getline(file, line)) {
            stringstream ss(line);
            string key;
            int value;
            if (ss >> key >> value) {
                key = toUpperCase(key);
                if (key == "LOW") low = value;
                if (key == "HIGH") high = value;
                if (key == "SECRET") {
                    secret = value;
                    secretGiven = true;
                }
            }
        }
    } else {
        hackerLine("no [FIREWALL] section in this world - using the standard firewall (1 to 1000).");
    }
    if (low >= high || (long long)high - low > 100000000LL) {
        printResult(false, "Invalid LOW/HIGH in [FIREWALL] - using 1 to 1000.");
        low = 1;
        high = 1000;
    }
    if (!secretGiven || secret < low || secret > high) {
        secret = randomBetween(low, high);
    }

    int perfect = binarySearchMaxGuesses((long long)high - low + 1);
    int maxAttempts = perfect + 2;

    typeText("  An alien firewall locks the main computer. Find the secret port\n"
             "  between " + paint(to_string(low), CYAN) + " and " + paint(to_string(high), CYAN) + ".\n", 8);
    cout << "  After each wrong guess the firewall leaks a clue: HIGHER or LOWER.\n";
    cout << "  Attempts: " << maxAttempts << "   (a perfect hacker never needs more than "
         << perfect << ")\n";

    // --- The player hacks ---
    int lo = low, hi = high;          // what the clues still allow
    bool cracked = false;
    int used = 0;
    for (int attempt = 1; attempt <= maxAttempts; attempt++) {
        cout << "\n  POSSIBLE: " << padRight(to_string(lo) + " .. " + to_string(hi), 18)
             << rangeBar(low, high, lo, hi) << "\n";
        int guess = readInt("  ATTEMPT " + to_string(attempt) + "/" + to_string(maxAttempts)
                            + "  access port > ", low, high);
        used = attempt;
        if (guess == secret) {
            cracked = true;
            break;
        }
        bool wasted = (guess < lo || guess > hi);
        if (guess < secret) {
            printResult(false, "ACCESS DENIED - the port is HIGHER than " + to_string(guess));
            if (guess + 1 > lo) lo = guess + 1;
        } else {
            printResult(false, "ACCESS DENIED - the port is LOWER than " + to_string(guess));
            if (guess - 1 < hi) hi = guess - 1;
        }
        if (wasted) {
            cout << paint("  (wasted guess: the earlier clues had already ruled that number out)", GRAY) << "\n";
        }
    }

    int points = 0;
    cout << "\n";
    if (cracked) {
        cout << paint("  *** ACCESS GRANTED - FIREWALL DOWN! ***", GREEN) << "\n";
        cout << "  Port " << secret << " cracked in " << used << " guess(es).\n";
        if (used <= perfect) {
            points = 100;
            printResult(true, "Binary-search speed! Full 100 points.");
            awardBadge(used == 1 ? "LUCKY STRIKE" : "BINARY NINJA");
        } else {
            points = 100 - 20 * (used - perfect);
            printResult(false, to_string(used - perfect) + " guess(es) more than binary search needs: -"
                        + to_string(20 * (used - perfect)) + " points.");
        }
    } else {
        printResult(false, "FIREWALL LOCKDOWN! The port was " + to_string(secret) + ". 0 points.");
    }

    // --- The Mission Computer shows binary search on the same port ---
    cout << "\n  " << paint("Mission Computer (binary search) on the same port:", CYAN) << "\n    ";
    int a = low, b = high, steps = 0;
    while (a <= b) {
        int mid = a + (b - a) / 2;    // the middle of what is still possible
        steps++;
        if (mid == secret) {
            cout << paint(to_string(mid) + " FOUND", GREEN);
            break;
        }
        if (mid < secret) {
            cout << mid << " higher -> ";
            a = mid + 1;
        } else {
            cout << mid << " lower -> ";
            b = mid - 1;
        }
        if (steps % 5 == 0) {
            cout << "\n    ";
        }
    }
    cout << "\n    (" << steps << " guesses)\n";

    printAlgoIntel({
        "Binary search: always guess the MIDDLE of what is still possible.",
        "Every HIGHER/LOWER clue throws away half of the numbers.",
        "1000 numbers -> 500 -> 250 -> ... -> 1: at most 10 guesses.",
        "Linear search (1, 2, 3, ...) could need all 1000 guesses.",
        "Time: O(log n). It only works because the numbers are in order."
    });
    return points;
}

/* ==================================================================
   PART 11
   ------------------------------------------------------------------
   LEVEL 8 - LAUNCH SEQUENCE         (Topological Sort, Kahn)  NEW
   ------------------------------------------------------------------
   Story : start the ship's systems in a safe order and fly home.
   Player: types the task numbers in order. Starting a task before the
           tasks it depends on is a SYSTEM ERROR.
   Algo  : Kahn's algorithm counts how many tasks each task still waits
           for. Tasks that wait for nothing are ready; finishing one
           unlocks the next. If some tasks never unlock, the rules form
           a loop and no launch order exists.
   Points: 100 - 20 for every system error (never below 0).
   World file (optional):   [LAUNCH]
                            TASKS 3
                            Power_Core
                            Engines
                            Liftoff
                            RULES 2
                            Power_Core Engines   <- Power_Core BEFORE Engines
                            Engines Liftoff
   ================================================================== */

// Used when the world file has no [LAUNCH] section
const string DEFAULT_LAUNCH =
    "TASKS 7\n"
    "Engines\nNavigation\nLiftoff\nPower_Core\nShields\nFuel_Pumps\nLife_Support\n"
    "RULES 9\n"
    "Power_Core Life_Support\nPower_Core Fuel_Pumps\nPower_Core Navigation\n"
    "Power_Core Shields\nFuel_Pumps Engines\nNavigation Engines\n"
    "Engines Liftoff\nShields Liftoff\nLife_Support Liftoff\n";

int taskIndex(const string &name, const vector<string> &tasks) {
    for (int i = 0; i < (int)tasks.size(); i++) {
        if (tasks[i] == name) {
            return i;
        }
    }
    return -1;
}

// Reads TASKS and RULES. A rule "A B" means A must be done BEFORE B.
bool readLaunchPlan(stringstream &file, vector<string> &tasks, vector<pair<int, int> > &rules) {
    string word;
    int taskCount = 0, ruleCount = 0;
    file >> word >> taskCount;
    if (!file || taskCount <= 0 || taskCount > MAX_TASKS) {
        printResult(false, "Error: invalid TASKS count in [LAUNCH].");
        return false;
    }
    for (int i = 0; i < taskCount; i++) {
        string name;
        file >> name;
        if (!file) {
            printResult(false, "Error: missing task names in [LAUNCH].");
            return false;
        }
        tasks.push_back(name);
    }
    file >> word >> ruleCount;
    if (!file || ruleCount < 0 || ruleCount > MAX_RULES) {
        printResult(false, "Error: invalid RULES count in [LAUNCH].");
        return false;
    }
    for (int i = 0; i < ruleCount; i++) {
        string before, after;
        file >> before >> after;
        int a = taskIndex(before, tasks);
        int b = taskIndex(after, tasks);
        if (!file || a == -1 || b == -1) {
            printResult(false, "Error: rule " + to_string(i + 1) + " in [LAUNCH] uses an unknown task.");
            return false;
        }
        rules.push_back(make_pair(a, b));
    }
    return true;
}

/* Kahn's algorithm. Returns a launch order. If the order is shorter than
   the number of tasks, the rules contain a loop. */
vector<int> kahnOrder(int taskCount, const vector<pair<int, int> > &rules) {
    vector<int> waitingFor(taskCount, 0);       // in-degree: tasks still needed first
    vector<vector<int> > unlocks(taskCount);    // tasks that wait for this task
    for (int i = 0; i < (int)rules.size(); i++) {
        unlocks[rules[i].first].push_back(rules[i].second);
        waitingFor[rules[i].second]++;
    }

    queue<int> ready;                            // tasks that wait for nothing
    for (int t = 0; t < taskCount; t++) {
        if (waitingFor[t] == 0) {
            ready.push(t);
        }
    }

    vector<int> order;
    while (!ready.empty()) {
        int t = ready.front();
        ready.pop();
        order.push_back(t);
        for (int k = 0; k < (int)unlocks[t].size(); k++) {
            int next = unlocks[t][k];
            waitingFor[next]--;                  // one requirement done
            if (waitingFor[next] == 0) {
                ready.push(next);                // all requirements done
            }
        }
    }
    return order;
}

void liftoffAnimation() {
    const char *rocket[] = {
        "           /\\",
        "          /  \\",
        "         | AQ |",
        "         |    |",
        "        /| () |\\",
        "       /_|____|_\\",
        "          /\\/\\",
        "         ( ** )",
        "          \\  /"
    };
    cout << "\n";
    for (int t = 3; t >= 1; t--) {
        typeText(paint("  T-minus " + to_string(t) + " ...", YELLOW) + "\n", 25);
        sleepMs(useAnimation ? 350 : 0);
    }
    for (int i = 0; i < 9; i++) {
        cout << paint(rocket[i], i < 6 ? WHITE : (i == 7 ? RED : YELLOW)) << "\n";
    }
    typeText(paint("  *** LIFTOFF! ASTRO AND THE CREW ARE FLYING HOME! ***", GREEN) + "\n", 15);
}

int level8Launch() {
    vector<string> tasks;
    vector<pair<int, int> > rules;

    stringstream file;
    if (!loadSection("[LAUNCH]", file, false)) {
        hackerLine("no [LAUNCH] section in this world - loading the standard launch checklist.");
        file.clear();
        file.str(DEFAULT_LAUNCH);
    }
    if (!readLaunchPlan(file, tasks, rules)) {
        return 0;
    }
    int n = tasks.size();

    // --- The Mission Computer checks the plan first ---
    hackerLine("checking the launch rules with Kahn's algorithm ...");
    vector<int> order = kahnOrder(n, rules);
    if ((int)order.size() < n) {
        vector<bool> inOrder(n, false);
        for (int i = 0; i < (int)order.size(); i++) {
            inOrder[order[i]] = true;
        }
        string stuck;
        for (int t = 0; t < n; t++) {
            if (!inOrder[t]) {
                stuck += tasks[t] + " ";
            }
        }
        printResult(false, "IMPOSSIBLE LAUNCH PLAN! These tasks are stuck in a loop (or wait for one):");
        cout << "      " << paint(stuck, YELLOW) << "\n";
        cout << paint("  0 points (the ship stays grounded for repairs).", RED) << "\n";
        return 0;
    }
    hackerLine("plan is valid. a safe launch order exists.");

    // needs[t] = the tasks that must be done before task t
    vector<vector<int> > needs(n);
    for (int i = 0; i < (int)rules.size(); i++) {
        needs[rules[i].second].push_back(rules[i].first);
    }

    typeText("  Start every system in a safe order, then lift off!\n", 8);
    cout << "\n" << paint("  LAUNCH CHECKLIST", CYAN) << "\n";
    for (int t = 0; t < n; t++) {
        cout << "   [" << (t + 1) << "] " << tasks[t] << "\n";
    }
    cout << "\n" << paint("  RULES (the left task must be done BEFORE the right task)", CYAN) << "\n";
    for (int i = 0; i < (int)rules.size(); i++) {
        cout << "   " << padRight(tasks[rules[i].first], 16) << " -> " << tasks[rules[i].second] << "\n";
    }
    cout << "\n  Type task numbers in launch order. Several at once is fine (e.g. 4 6).\n";
    cout << "  Every SYSTEM ERROR costs 20 points.\n";

    // --- The player runs the checklist ---
    vector<bool> done(n, false);
    int doneCount = 0;
    int errors = 0;
    vector<int> myOrder;
    while (doneCount < n) {
        string text = readLine("\n  [" + to_string(doneCount) + "/" + to_string(n) + " online | errors: "
                               + to_string(errors) + "]  next task(s) > ");
        stringstream ss(text);
        string token;
        while (ss >> token) {
            stringstream number(token);
            int k;
            string extra;
            if (!(number >> k) || (number >> extra) || k < 1 || k > n) {
                cout << paint("  >> '" + token + "' is not a task number (1-" + to_string(n) + ").", RED) << "\n";
                continue;
            }
            int t = k - 1;
            if (done[t]) {
                cout << "  >> " << tasks[t] << " is already online.\n";
                continue;
            }
            string missing;
            for (int p = 0; p < (int)needs[t].size(); p++) {
                if (!done[needs[t][p]]) {
                    missing += (missing.empty() ? "" : ", ") + tasks[needs[t][p]];
                }
            }
            if (!missing.empty()) {
                errors++;
                printResult(false, "SYSTEM ERROR: " + tasks[t] + " needs " + missing + " first!  (-20)");
                continue;
            }
            done[t] = true;
            doneCount++;
            myOrder.push_back(t);
            printResult(true, tasks[t] + " ... ONLINE");
        }
    }

    int points = 100 - 20 * errors;
    if (points < 0) {
        points = 0;
    }
    if (errors == 0) {
        printResult(true, "PERFECT LAUNCH! Zero system errors.");
        awardBadge("LAUNCH COMMANDER");
    } else {
        printResult(false, to_string(errors) + " system error(s): -" + to_string(20 * errors) + " points.");
    }
    liftoffAnimation();

    cout << "\n  " << paint("Mission Computer (Kahn's algorithm) launch order:", CYAN) << "\n    ";
    for (int i = 0; i < (int)order.size(); i++) {
        cout << tasks[order[i]] << (i + 1 < (int)order.size() ? " -> " : "\n");
        if ((i + 1) % 4 == 0 && i + 1 < (int)order.size()) {
            cout << "\n    ";
        }
    }
    cout << "    (Other orders can be correct too - any order that keeps every rule works.)\n";

    printAlgoIntel({
        "Topological sort = an order of tasks that keeps every rule.",
        "Kahn's algorithm counts what each task still waits for (in-degree).",
        "Tasks that wait for nothing go into a queue. Taking one out",
        "unlocks the tasks that waited for it.",
        "If some tasks never unlock, the rules form a loop: no order exists.",
        "Time: O(V + E)  (V = tasks, E = rules)."
    });
    return points;
}

/* ==================================================================
   PART 12
   ------------------------------------------------------------------
   FINAL STAGE - HALL OF FAME                   (Merge Sort, stable)
   ------------------------------------------------------------------
   Scores are kept in hall_of_fame.txt next to the game, so they stay
   after the game is closed. The first time (or after a reset) the
   list starts from the [HALL] section of the world file.
   Sorting: high score first. On a tie the pilot who joined first stays
   first - merge sort is STABLE, so equal scores keep their order.
   File format (names may contain spaces, the score is the last word):
       [HALL]
       PLAYERS 2
       Nova 512
       Nafees Munsarim 640
   ================================================================== */

struct Pilot {
    string name;
    int score;
    bool isNew;      // the pilot who just finished a mission
};

/* Reads "PLAYERS n" and then n lines of "name score".
   The score is the LAST word, so names with spaces work. */
void readPilots(stringstream &data, vector<Pilot> &pilots) {
    string line;
    int expected = -1;
    while (getline(data, line)) {
        line = trimLine(line);
        if (line.empty()) {
            continue;
        }
        if (expected == -1) {
            stringstream first(line);
            string word;
            int count;
            if (first >> word >> count && toUpperCase(word) == "PLAYERS") {
                expected = (count < 0) ? 0 : (count > MAX_PLAYERS ? MAX_PLAYERS : count);
                continue;
            }
            expected = MAX_PLAYERS;         // no PLAYERS line: read every line
        }
        if ((int)pilots.size() >= expected) {
            break;
        }
        size_t lastSpace = line.find_last_of(" \t");
        if (lastSpace == string::npos) {
            continue;                       // broken line: skip it
        }
        string name = trimLine(line.substr(0, lastSpace));
        stringstream scoreText(line.substr(lastSpace + 1));
        int score;
        string extra;
        if (name.empty() || !(scoreText >> score) || (scoreText >> extra)) {
            continue;
        }
        Pilot p = {name, score, false};
        pilots.push_back(p);
    }
}

// Loads hall_of_fame.txt, or the world's [HALL] section if nothing is saved yet
string loadPilots(vector<Pilot> &pilots) {
    stringstream data;
    if (fileExists(HALL_FILE) && loadSectionFrom(HALL_FILE, "[HALL]", data, false)) {
        readPilots(data, pilots);
        return HALL_FILE;
    }
    stringstream worldData;
    if (loadSection("[HALL]", worldData, false)) {
        readPilots(worldData, pilots);
        return worldFileName + " (no saved scores yet)";
    }
    return "nowhere (empty Hall of Fame)";
}

// Extra feature (Save): writes the sorted list to hall_of_fame.txt
bool savePilots(const vector<Pilot> &pilots) {
    ofstream out(HALL_FILE.c_str());
    if (!out) {
        return false;
    }
    int count = (int)pilots.size() > MAX_PLAYERS ? MAX_PLAYERS : (int)pilots.size();
    out << "// Hall of Fame - Astro's Algorithmic Quest\n";
    out << "// Saved automatically after every mission (high score first).\n";
    out << "// Format: pilot name (spaces allowed), then the score.\n";
    out << "[HALL]\n";
    out << "PLAYERS " << count << "\n";
    for (int i = 0; i < count; i++) {
        out << pilots[i].name << " " << pilots[i].score << "\n";
    }
    return out.good();
}

// Merges two sorted halves: [left..mid] and [mid+1..right]
void mergePilots(vector<Pilot> &a, int left, int mid, int right, vector<Pilot> &temp) {
    int i = left, j = mid + 1, k = 0;
    while (i <= mid && j <= right) {
        // ">=" keeps the pilot who joined first in front on a tie
        if (a[i].score >= a[j].score) {
            temp[k++] = a[i++];
        } else {
            temp[k++] = a[j++];
        }
    }
    while (i <= mid) {
        temp[k++] = a[i++];
    }
    while (j <= right) {
        temp[k++] = a[j++];
    }
    for (int t = 0; t < k; t++) {
        a[left + t] = temp[t];
    }
}

// Merge sort: O(n log n), high score to low score
void mergeSortPilots(vector<Pilot> &a, int left, int right, vector<Pilot> &temp) {
    if (left >= right) {
        return;
    }
    int mid = left + (right - left) / 2;
    mergeSortPilots(a, left, mid, temp);
    mergeSortPilots(a, mid + 1, right, temp);
    mergePilots(a, left, mid, right, temp);
}

void printPilotLine(int rank, const Pilot &p) {
    string color = WHITE;
    if (rank == 1) color = YELLOW;      // gold
    if (rank == 2) color = CYAN;        // silver
    if (rank == 3) color = MAGENTA;     // bronze
    if (p.isNew) color = GREEN;
    cout << "   " << paint(padRight(to_string(rank) + ".", 6) + padRight(p.name, 22)
                          + padRight(to_string(p.score), 7) + (p.isNew ? "<< YOU" : ""), color) << "\n";
}

/* Shows the Top 10. If newPilotName is not empty, that pilot is added,
   ranked, and the whole list is saved to hall_of_fame.txt. */
void showHallOfFame(const string &newPilotName, int newPilotScore) {
    vector<Pilot> pilots;
    string source = loadPilots(pilots);

    bool hasNewPilot = !newPilotName.empty();
    if (hasNewPilot) {
        Pilot me = {newPilotName, newPilotScore, true};
        pilots.push_back(me);              // joins last, so loses ties
    }
    if (pilots.size() > 1) {
        vector<Pilot> temp(pilots.size());
        mergeSortPilots(pilots, 0, pilots.size() - 1, temp);
    }

    int myRank = -1;
    for (int i = 0; i < (int)pilots.size(); i++) {
        if (pilots[i].isNew) {
            myRank = i + 1;
        }
    }

    cout << "\n" << paint("  ============ HALL OF FAME :: TOP 10 ============", YELLOW) << "\n";
    cout << paint("   RANK  PILOT                 SCORE", GRAY) << "\n";
    if (pilots.empty()) {
        cout << "   (empty - finish a mission to be the first legend!)\n";
    }
    int shown = (pilots.size() < 10) ? pilots.size() : 10;
    for (int i = 0; i < shown; i++) {
        printPilotLine(i + 1, pilots[i]);
    }
    if (myRank > 10) {
        cout << "   ...\n";
        printPilotLine(myRank, pilots[myRank - 1]);
    }
    cout << paint("  ================================================", YELLOW) << "\n";

    if (hasNewPilot) {
        cout << "  Pilot " << paint(newPilotName, GREEN) << " ranked " << paint("#" + to_string(myRank), GREEN)
             << " out of " << pilots.size() << " pilots.\n";
        if (myRank == 1) {
            cout << paint("  NEW RECORD! You are the best pilot in the galaxy!", YELLOW) << "\n";
        }
        if (savePilots(pilots)) {
            printResult(true, "Hall of Fame saved to: " + fullPath(HALL_FILE));
        } else {
            printResult(false, "Could not save " + HALL_FILE + " (is the folder read-only?)");
        }
    } else {
        cout << paint("  Loaded from: " + source, GRAY) << "\n";
    }
}

// Deletes hall_of_fame.txt, so the list starts again from the world file
void resetHallOfFame() {
    if (!fileExists(HALL_FILE)) {
        cout << "  There are no saved scores yet.\n";
        return;
    }
    if (!askYesNo("  Delete ALL saved scores in " + HALL_FILE + "? (Y/N) > ")) {
        cout << "  Nothing was deleted.\n";
        return;
    }
    if (remove(HALL_FILE.c_str()) == 0) {
        printResult(true, "Hall of Fame reset. It starts again from the world file.");
    } else {
        printResult(false, "Could not delete " + HALL_FILE + ".");
    }
}

/* ==================================================================
   PART 13  -  MENUS, THE MISSION AND main()
   ------------------------------------------------------------------
   Command line options (all optional):
       --no-color   plain text (for terminals without colors)
       --fast       no typing animation
       --seed=N     same random numbers every run (for testing)
       any other word is used as the world file, e.g.  test_world_1
   ================================================================== */

// Title, algorithm and module name of every level
struct LevelInfo {
    string title;
    string algorithm;
    string module;
};
const int LEVEL_COUNT = 8;
const LevelInfo LEVELS[LEVEL_COUNT] = {
    {"SPACE FLIGHT",    "Bellman-Ford shortest path",      "flight.bellman_ford"},
    {"AIRLOCK DOOR",    "Longest Common Subsequence (DP)", "door.lcs"},
    {"RESCUE MAZE",     "Breadth-First Search (BFS)",      "maze.bfs"},
    {"CARGO BAY",       "Fractional Knapsack (greedy)",    "cargo.greedy"},
    {"SIGNAL HOME",     "Huffman Coding",                  "signal.huffman"},
    {"NETWORK REBUILD", "Kruskal's MST + Disjoint Sets",   "network.kruskal"},
    {"FIREWALL HACK",   "Binary Search",                   "firewall.binary_search"},
    {"LAUNCH SEQUENCE", "Topological Sort (Kahn)",         "launch.kahn"}
};

// Plays one level and returns its points (-1 = GAME OVER in Level 1)
int playLevel(int number) {
    const LevelInfo &info = LEVELS[number - 1];
    printLevelBanner("LEVEL " + to_string(number), info.title, info.algorithm, info.module);
    int points = 0;
    switch (number) {
        case 1: points = level1Flight();   break;
        case 2: points = level2Door();     break;
        case 3: points = level3Maze();     break;
        case 4: points = level4Cargo();    break;
        case 5: points = level5Signal();   break;
        case 6: points = level6Network();  break;
        case 7: points = level7Firewall(); break;
        case 8: points = level8Launch();   break;
    }
    if (points >= 0) {
        cout << paint("  LEVEL " + to_string(number) + " POINTS: " + to_string(points), YELLOW) << "\n";
    }
    return points;
}

// Keeps letters, digits, single spaces, '_', '-' and '.' (max 20 characters)
string cleanPilotName(const string &typed) {
    string name;
    for (int i = 0; i < (int)typed.length(); i++) {
        char ch = typed[i];
        if (isalnum((unsigned char)ch) || ch == '_' || ch == '-' || ch == '.') {
            name += ch;
        } else if ((ch == ' ' || ch == '\t') && !name.empty() && name[name.length() - 1] != ' ') {
            name += ' ';
        }
    }
    if (name.length() > 20) {
        name = name.substr(0, 20);
    }
    return trimLine(name);
}

string rankTitle(int score) {
    if (score >= 700) return "LEGENDARY ALGO-HACKER";
    if (score >= 600) return "ELITE STAR PILOT";
    if (score >= 450) return "SPACE ENGINEER";
    if (score >= 300) return "STAR CADET";
    return "ROOKIE (the galaxy believes in you!)";
}

void printMissionReport(const string &pilot, const int scores[], int total) {
    string border = "  +" + string(62, '=') + "+";
    cout << paint(border, MAGENTA) << "\n";
    cout << paint("  |", MAGENTA) << paint(padRight("  MISSION REPORT  //  Pilot " + pilot, 62), WHITE)
         << paint("|", MAGENTA) << "\n";
    cout << paint(border, MAGENTA) << "\n";
    cout << paint("   LV  MISSION            ALGORITHM                         POINTS", GRAY) << "\n";
    for (int i = 0; i < LEVEL_COUNT; i++) {
        cout << "   " << padRight(to_string(i + 1), 4) << padRight(LEVELS[i].title, 19)
             << padRight(LEVELS[i].algorithm, 34) << paint(to_string(scores[i]), YELLOW) << "\n";
    }
    cout << "   " << string(61, '-') << "\n";
    cout << "   " << padRight("TOTAL", 57) << paint(to_string(total), GREEN) << "\n\n";
    cout << "   BADGES : ";
    if (earnedBadges.empty()) {
        cout << paint("none yet - match the Mission Computer to earn them", GRAY);
    }
    for (int i = 0; i < (int)earnedBadges.size(); i++) {
        cout << paint("[" + earnedBadges[i] + "] ", YELLOW);
        if (i % 3 == 2 && i + 1 < (int)earnedBadges.size()) {
            cout << "\n            ";          // 3 badges per line
        }
    }
    cout << "\n   TITLE  : " << paint(rankTitle(total), CYAN) << "\n";
}

// [1] START MISSION: all 8 levels, then the Hall of Fame
void playFullMission() {
    clearScreen();
    cout << paint("  ============ NEW MISSION ============", MAGENTA) << "\n\n";
    string pilot = cleanPilotName(readLine("  Enter your pilot name (spaces allowed): "));
    if (pilot.empty()) {
        pilot = "Astro";
        cout << "  No name? Then you are simply... Astro.\n";
    }
    earnedBadges.clear();

    cout << "\n" << paint("  [ INCOMING TRANSMISSION :: PRIORITY OMEGA ]", RED) << "\n";
    typeText("  Year 2149. Station Omega went dark after a solar storm.\n"
             "  Its crew is trapped, its doors are sealed and its network is fried.\n"
             "  Mission Control has one pilot left... " + paint(pilot, GREEN) + ".\n"
             "  Your Mission Computer knows 8 algorithms. YOU make the moves,\n"
             "  then it shows the perfect answer. Match it for bonuses and badges.\n", 10);
    waitForEnter();

    int scores[LEVEL_COUNT] = {0};
    int total = 0;
    for (int level = 1; level <= LEVEL_COUNT; level++) {
        clearScreen();
        int points = playLevel(level);
        if (level == 1 && points < 0) {
            cout << "\n" << paint("  MISSION FAILED AT LEVEL 1 - the ship never left Earth.", RED) << "\n";
            cout << "  (No Hall of Fame entry. Try another world in EXTRAS.)\n";
            waitForEnter();
            return;
        }
        if (points < 0) {
            points = 0;
        }
        scores[level - 1] = points;
        total += points;
        cout << "\n" << paint("  TOTAL SCORE: " + to_string(total), WHITE) << "\n";

        if (level < LEVEL_COUNT) {
            string answer = toUpperCase(readLine(paint("\n  [ ENTER = next level  |  Q = abort mission ] ", GRAY)));
            if (answer == "Q" && askYesNo("  Abort the mission? Your score will NOT be saved. (Y/N) > ")) {
                return;
            }
        }
    }

    waitForEnter();
    clearScreen();
    loadingBar("uploading mission data");
    printMissionReport(pilot, scores, total);
    printLevelBanner("FINAL", "HALL OF FAME", "Merge Sort (stable)", "hall.merge_sort");
    showHallOfFame(pilot, total);
    waitForEnter();
}

// [2] PRACTICE: play one level, nothing is saved
void practiceMenu() {
    while (true) {
        clearScreen();
        cout << paint("  ============ PRACTICE (scores are not saved) ============", MAGENTA) << "\n\n";
        for (int i = 0; i < LEVEL_COUNT; i++) {
            cout << "   " << paint("[" + to_string(i + 1) + "]", MAGENTA) << " "
                 << padRight(LEVELS[i].title, 18) << paint(LEVELS[i].algorithm, GRAY) << "\n";
        }
        cout << "   " << paint("[9]", MAGENTA) << " " << padRight("HALL OF FAME", 18) << paint("Merge Sort", GRAY) << "\n";
        cout << "   " << paint("[0]", MAGENTA) << " Back\n";
        int choice = readInt(paint("\n  practice@astro:~$ ", GREEN), 0, 9);
        if (choice == 0) {
            return;
        }
        clearScreen();
        if (choice == 9) {
            printLevelBanner("FINAL", "HALL OF FAME", "Merge Sort (stable)", "hall.merge_sort");
            showHallOfFame("", 0);
        } else {
            int points = playLevel(choice);
            if (choice == 1 && points < 0) {
                cout << paint("  This world's star map cannot be flown (the full mission would end here).", RED) << "\n";
            }
        }
        waitForEnter();
    }
}

// [4] EXTRAS
void extrasMenu() {
    while (true) {
        clearScreen();
        cout << paint("  ============ EXTRAS ============", MAGENTA) << "\n\n";
        cout << "   " << paint("[1]", MAGENTA) << " Huffman encode + decode demo (Level 5)\n";
        cout << "   " << paint("[2]", MAGENTA) << " Change world file   " << paint("(now: " + worldFileName + ")", GRAY) << "\n";
        cout << "   " << paint("[3]", MAGENTA) << " Reset Hall of Fame\n";
        cout << "   " << paint("[0]", MAGENTA) << " Back\n";
        cout << paint("\n   Fuel loop (L1), door hints (L2), maze path (L3) and saving (Hall of Fame)\n"
                      "   are built into the levels.", GRAY) << "\n";
        int choice = readInt(paint("\n  extras@astro:~$ ", GREEN), 0, 3);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            huffmanDecodeDemo();
        } else if (choice == 2) {
            cout << "\n  Worlds: built-in, astro_world, sample_world, test_world_1, test_world_2,\n"
                 << "  test_fuel_loop, test_low_fuel, test_no_route, test_max_size,\n"
                 << "  test_format_world, test_new_levels   (files live in the 'worlds' folder)\n";
            chooseWorldFile();
        } else {
            resetHallOfFame();
        }
        waitForEnter();
    }
}

void howToPlay() {
    clearScreen();
    cout << paint("  ============ HOW TO PLAY ============", MAGENTA) << "\n\n";
    cout << "  * " << paint("START MISSION", WHITE) << " plays all 8 levels in a row. Your total score\n"
         << "    goes into the Hall of Fame (saved in hall_of_fame.txt).\n"
         << "  * Every level is a puzzle. " << paint("YOU", YELLOW) << " make the moves, then the Mission\n"
         << "    Computer shows the perfect answer found by a real algorithm.\n"
         << "    Match it to earn a " << paint("PERFECT bonus", GREEN) << " and a " << paint("badge", YELLOW) << ".\n"
         << "  * Type a number or a word and press ENTER. In the maze type moves\n"
         << "    like DDSS (W=up A=left S=down D=right) and press ENTER.\n"
         << "  * Only Level 1 can end the mission (if the star map is broken).\n"
         << "    Failing another level just gives 0 points for it.\n"
         << "  * PRACTICE lets you train on one level without saving a score.\n\n";
    cout << paint("   LV  MISSION            ALGORITHM", GRAY) << "\n";
    for (int i = 0; i < LEVEL_COUNT; i++) {
        cout << "   " << padRight(to_string(i + 1), 4) << padRight(LEVELS[i].title, 19) << LEVELS[i].algorithm << "\n";
    }
    cout << "   " << padRight("--", 4) << padRight("HALL OF FAME", 19) << "Merge Sort (stable)\n\n";
    cout << "  Full guide with every algorithm explained: " << paint("GAME_MANUAL.txt", CYAN) << "\n";
    waitForEnter();
}

void settingsMenu() {
    while (true) {
        clearScreen();
        cout << paint("  ============ SETTINGS ============", MAGENTA) << "\n\n";
        cout << "   " << paint("[1]", MAGENTA) << " Colors      : " << (useColors ? paint("ON", GREEN) : "OFF") << "\n";
        cout << "   " << paint("[2]", MAGENTA) << " Animations  : " << (useAnimation ? paint("ON", GREEN) : "OFF") << "\n";
        cout << "   " << paint("[0]", MAGENTA) << " Back\n\n";
        cout << "  Tip: if you see strange symbols like [92m, turn Colors OFF.\n";
        int choice = readInt(paint("\n  settings@astro:~$ ", GREEN), 0, 2);
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            useColors = !useColors;
        } else {
            useAnimation = !useAnimation;
        }
        saveSettings();                    // remembered for the next time
    }
}

void showCredits() {
    clearScreen();
    string border = "  +" + string(72, '=') + "+";
    cout << "\n" << paint(border, MAGENTA) << "\n";
    cout << paint("  |", MAGENTA) << padRight("", 72) << paint("|", MAGENTA) << "\n";
    cout << paint("  |", MAGENTA) << paint(padRight("                             C R E D I T S", 72), CYAN)
         << paint("|", MAGENTA) << "\n";
    cout << paint("  |", MAGENTA) << padRight("", 72) << paint("|", MAGENTA) << "\n";
    cout << paint("  |  ", MAGENTA);
    typeText(paint("Made by Nafees Munsarim, an updated version of Algorithms Lab Project", WHITE), 25);
    cout << paint(" |", MAGENTA) << "\n";
    cout << paint("  |", MAGENTA) << padRight("", 72) << paint("|", MAGENTA) << "\n";
    cout << paint(border, MAGENTA) << "\n\n";
    cout << paint("   Algorithms inside:", GRAY) << "\n";
    cout << "   Bellman-Ford . LCS (Dynamic Programming) . Breadth-First Search\n"
         << "   Fractional Knapsack . Huffman Coding . Kruskal + Disjoint Sets\n"
         << "   Binary Search . Topological Sort (Kahn) . Merge Sort\n\n";
    cout << paint("   Thanks for playing, pilot. The galaxy is safer because of you.", GREEN) << "\n";
    waitForEnter();
}

void bootSequence() {
    clearScreen();
    hackerLine("establishing secure uplink to Mission Control ...");
    loadingBar("loading 9 algorithm modules");
    hackerLine("spoofing station handshake ... done");
    hackerLine("bypassing alien firewall ..... done");
    cout << paint("  ACCESS GRANTED", GREEN) << "\n";
    sleepMs(useAnimation ? 400 : 0);
}

void menuLine(const string &key, const string &label, const string &description) {
    cout << "   " << paint("[" + key + "]", MAGENTA) << " " << paint(padRight(label, 15), WHITE)
         << paint(description, GRAY) << "\n";
}

void showMainMenu(bool animateTitle) {
    clearScreen();
    printTitleBanner(animateTitle);
    cout << "\n";
    menuLine("1", "START MISSION", "play all 8 levels + Hall of Fame");
    menuLine("2", "PRACTICE", "train on one level");
    menuLine("3", "HALL OF FAME", "the best pilots in the galaxy");
    menuLine("4", "EXTRAS", "decode demo, change world, reset scores");
    menuLine("5", "HOW TO PLAY", "rules, controls and levels");
    menuLine("6", "SETTINGS", string("colors ") + (useColors ? "ON" : "OFF")
                                + " | animations " + (useAnimation ? "ON" : "OFF"));
    menuLine("7", "CREDITS", "who made this");
    menuLine("0", "EXIT", "log out");
    cout << "\n   " << paint("[ UPLINK: SECURE ]", GREEN) << "  "
         << paint("[ WORLD: " + worldFileName + " ]", GRAY) << "\n";
}

int main(int argc, char *argv[]) {
    srand((unsigned)time(NULL));
    initConsole();

    // Command line options (they win over the saved settings)
    bool noColorOption = false, fastOption = false;
    string worldArgument = "";
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--no-color") {
            noColorOption = true;
        } else if (arg == "--fast") {
            fastOption = true;
        } else if (arg.substr(0, 7) == "--seed=") {
            srand((unsigned)atoi(arg.substr(7).c_str()));   // same "random" game every time (testing)
        } else {
            worldArgument = arg;
        }
    }
    bool noColorWanted = noColorOption || getenv("NO_COLOR") != NULL;
    if (!loadSettings() && useColors && !noColorWanted) {
        displayCheck();                    // first start only: can this terminal show colors?
    }
    if (noColorWanted) {
        useColors = false;
    }
    if (fastOption) {
        useAnimation = false;
    }

    bootSequence();

    // World: the one on the command line, else worlds/astro_world.txt, else the built-in world
    string found = findWorldFile(worldArgument.empty() ? "astro_world.txt" : worldArgument);
    if (found.empty()) {
        if (!worldArgument.empty()) {
            printResult(false, "Could not find '" + worldArgument + "' - playing the built-in world.");
            sleepMs(1500);
        }
        found = BUILT_IN_WORLD;
    }
    worldFileName = found;

    bool firstTime = true;
    while (true) {
        showMainMenu(firstTime);
        firstTime = false;
        string choice = readLine(paint("\n  root@astro:~$ ", GREEN));
        if (choice == "1") {
            playFullMission();
        } else if (choice == "2") {
            practiceMenu();
        } else if (choice == "3") {
            clearScreen();
            showHallOfFame("", 0);
            waitForEnter();
        } else if (choice == "4") {
            extrasMenu();
        } else if (choice == "5") {
            howToPlay();
        } else if (choice == "6") {
            settingsMenu();
        } else if (choice == "7") {
            showCredits();
        } else if (choice == "0") {
            typeText(paint("\n  > connection closed. see you among the stars, pilot.\n", GREEN), 10);
            return 0;
        } else {
            cout << paint("  >> command not found: " + choice + "   (type a number from the menu)", RED) << "\n";
            sleepMs(800);
        }
    }
}
