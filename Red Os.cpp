#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <algorithm>
#include <chrono>
#include <thread>
#include <ctime>

const std::string RED   = "\033[1;31m";
const std::string RESET = "\033[0m";
const std::string VERSION = "Red Os version 1.0 (bloodbox)";
const std::string CONFIG_FILE = "redos_config.txt";

static std::map<std::string,std::string> settings;
static bool inBloodbox = false;

static void putRed(const std::string &s) { std::cout << RED << s << RESET; }
static void putLineRed(const std::string &s) { std::cout << RED << s << RESET << "\n"; }
static void clearScreen() { std::cout << "\033[2J\033[H"; }

static void bootLogo() {
    putLineRed(R"(
  _____          _    ____      
 |  __ \        | |  / __ \     
 | |__) |___  __| | | |  | |___ 
 |  _  // _ \/ _` | | |  | / __|
 | | \ \  __/ (_| | | |__| \__ \
 |_|  \_\___|\__,_|  \____/|___/
)");
}

static void loadSettings() {
    std::ifstream in(CONFIG_FILE);
    if (!in) return;
    std::string line;
    while (std::getline(in, line)) {
        auto pos = line.find('=');
        if (pos == std::string::npos) continue;
        settings[line.substr(0,pos)] = line.substr(pos+1);
    }
}

static void saveSettings() {
    std::ofstream out(CONFIG_FILE);
    for (auto &kv : settings) out << kv.first << "=" << kv.second << "\n";
}

static std::vector<std::string> splitWords(const std::string &s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (isspace((unsigned char)c)) {
            if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        } else cur.push_back(c);
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

static std::string joinFrom(const std::vector<std::string>&p, size_t i){
    std::string r;
    for (size_t j=i;j<p.size();++j){ if(j>i) r+=" "; r+=p[j]; }
    return r;
}

static void showSafetyWarning() {
    clearScreen();
    putLineRed("!!! SAFETY & EPILEPSY WARNING !!!");
    putLineRed("");
    putLineRed("This is a terminal-only simulation of Red OS using bright red text.");
    putLineRed("If you have photosensitive epilepsy or other light-triggered conditions,");
    putLineRed("do NOT continue without medical advice.");
    putLineRed("");
    putLineRed("If you experience dizziness, visual changes, twitching, loss of awareness,");
    putLineRed("or any discomfort, immediately close this program and seek medical help.");
    putLineRed("");
    putLineRed("Press Enter to accept the warning and continue to the terminal shell.");
    putLineRed("Or close the terminal to exit.");
    std::string dummy;
    std::getline(std::cin, dummy);
}

static void showHelp() {
    putLineRed("Commands:");
    putLineRed("  help                - show this help");
    putLineRed("  cls                 - clear screen");
    putLineRed("  ver                 - show version");
    putLineRed("  time                - show current time");
    putLineRed("  echo                - print text (usage: echo Hello world)");
    putLineRed("  calc                - evaluate expression (usage: calc 1 + 2 * 3)");
    putLineRed("  exit                - exit Red OS");
}

static void cmdTime() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    putLineRed(std::string("Current time: ") + std::ctime(&t));
}

static void cmdEcho(const std::string &arg) {
    putLineRed(arg);
}

static void cmdCalcEval(const std::string &expr) {
    std::vector<std::string> toks;
    std::string cur;
    for (char c: expr) {
        if (isspace((unsigned char)c)) continue;
        if (c=='+'||c=='-'||c=='*'||c=='/') {
            if(!cur.empty()){ toks.push_back(cur); cur.clear(); }
            toks.push_back(std::string(1,c));
        } else cur.push_back(c);
    }
    if(!cur.empty()) toks.push_back(cur);
    if (toks.empty()) { putLineRed("No expression."); return; }
    long long acc=0;
    try { acc = std::stoll(toks[0]); } catch(...) { putLineRed("Parse error."); return; }
    for (size_t i=1;i+1<toks.size(); i+=2) {
        std::string op = toks[i];
        long long val=0;
        try { val = std::stoll(toks[i+1]); } catch(...) { putLineRed("Parse error."); return; }
        if (op=="+") acc += val;
        else if (op=="-") acc -= val;
        else if (op=="*") acc *= val;
        else if (op=="/") {
            if (val==0) { putLineRed("Division by zero."); return; }
            acc /= val;
        } else { putLineRed("Unknown operator."); return; }
    }
    putLineRed(std::string("= ") + std::to_string(acc));
}

static void cmdBloodbox() {
    inBloodbox = true;
    clearScreen();
    putLineRed(R"(
  ____  _                 _ ____            
 |  _ \| |               | |  _ \           
 | |_) | | ___   ___   __| | |_) | _____  __
 |  _ <| |/ _ \ / _ \ / _` |  _ < / _ \ \/ /
 | |_) | | (_) | (_) | (_| | |_) | (_) >  < 
 |____/|_|\___/ \___/ \__,_|____/ \___/_/\_\
)");
}

static void exitBloodbox() {
    inBloodbox = false;
    clearScreen();
    bootLogo();
    putLineRed("Type 'help' for a list of commands.\n");
}

static bool handleInput(const std::string &line) {
    auto parts = splitWords(line);
    if (parts.empty()) return true;
    std::string cmd = parts[0];
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::tolower);

    if (inBloodbox) {
        if (cmd == "back") { exitBloodbox(); return true; }
        putLineRed("In bloodbox view. Type 'back' to return.");
        return true;
    }

    if (cmd=="help")      { showHelp(); return true; }
    if (cmd=="cls")       { clearScreen(); bootLogo(); return true; }
    if (cmd=="ver")       { putLineRed(VERSION); return true; }
    if (cmd=="time")      { cmdTime(); return true; }
    if (cmd=="echo") {
        if (parts.size() == 1) { putLineRed("Usage: echo <text>"); return true; }
        cmdEcho(joinFrom(parts,1));
        return true;
    }
    if (cmd=="calc") {
        if (parts.size() == 1) { putLineRed("Usage: calc <expression>"); return true; }
        cmdCalcEval(joinFrom(parts,1));
        return true;
    }
    if (cmd=="bloodbox")  { cmdBloodbox(); return true; }
    if (cmd=="exit" || cmd=="quit") { putLineRed("Goodbye."); return false; }

    putLineRed("Unknown command. Type 'help'.");
    return true;
}

int main() {
    loadSettings();
    showSafetyWarning();
    clearScreen();
    bootLogo();
    putLineRed("Type 'help' for a list of commands.\n");

    std::string line;
    while (true) {
        putRed("RedOS> ");
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;
        if (!handleInput(line)) break;
    }

    saveSettings();
    return 0;
}