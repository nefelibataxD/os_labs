#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <set>
#include <string>
#include <queue>
#include <cstdlib>
#include <algorithm>

using namespace std;

struct Job {
    string name;
    vector<string> deps;
    string cmd;
};

map<string, Job> jobs;
map<string, vector<string>> adj;
map<string, int> indegree;

vector<string> split(const string& s, char delim) {
    vector<string> res;
    string cur;
    stringstream ss(s);
    while (getline(ss, cur, delim)) {
        cur.erase(0, cur.find_first_not_of(" \t\r\n"));
        cur.erase(cur.find_last_not_of(" \t\r\n") + 1);
        if (!cur.empty()) res.push_back(cur);
    }
    return res;
}

bool parse_config(const string& filename) {
    ifstream f(filename);
    if (!f.is_open()) {
        cerr << "Ошибка: не могу открыть " << filename << endl;
        return false;
    }
    string line;
    while (getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto parts = split(line, ':');
        if (parts.size() < 2) {
            cerr << "Ошибка формата строки: " << line << endl;
            return false;
        }
        Job j;
        j.name = parts[0];
        if (parts.size() >= 3) j.cmd = parts[2];
        else j.cmd = "true";

        if (parts[1] != "none" && parts[1] != "-") {
            j.deps = split(parts[1], ',');
        }
        jobs[j.name] = j;
    }
    if (jobs.empty()) {
        cerr << "Ошибка: пустой конфиг" << endl;
        return false;
    }
    return true;
}

bool validate_dag() {
    for (auto& kv : jobs) {
        const string& u = kv.first;
        indegree[u] = 0;
        adj[u];
    }
    for (auto& kv : jobs) {
        const string& u = kv.first;
        for (const string& dep : kv.second.deps) {
            if (!jobs.count(dep)) {
                cerr << "Ошибка: джоба " << u << " зависит от несуществующей " << dep << endl;
                return false;
            }
            adj[dep].push_back(u);
            indegree[u]++;
        }
    }

    queue<string> q;
    map<string, int> deg = indegree;
    for (auto& kv : deg) {
        if (kv.second == 0) q.push(kv.first);
    }
    int visited = 0;
    while (!q.empty()) {
        string u = q.front(); q.pop();
        visited++;
        for (const string& v : adj[u]) {
            if (--deg[v] == 0) q.push(v);
        }
    }
    if (visited != (int)jobs.size()) {
        cerr << "Ошибка: в графе есть цикл!" << endl;
        return false;
    }

    map<string, vector<string>> undirected;
    for (auto& kv : adj) {
        for (const string& v : kv.second) {
            undirected[kv.first].push_back(v);
            undirected[v].push_back(kv.first);
        }
    }
    set<string> vis;
    queue<string> bfs;
    string start = jobs.begin()->first;
    bfs.push(start);
    vis.insert(start);
    while (!bfs.empty()) {
        string u = bfs.front(); bfs.pop();
        for (const string& v : undirected[u]) {
            if (!vis.count(v)) {
                vis.insert(v);
                bfs.push(v);
            }
        }
    }
    if (vis.size() != jobs.size()) {
        cerr << "Ошибка: граф не является связным (больше одной компоненты)!" << endl;
        return false;
    }

    bool has_start = false, has_end = false;
    for (auto& kv : indegree) {
        if (kv.second == 0) has_start = true;
        if (adj[kv.first].empty()) has_end = true;
    }
    if (!has_start || !has_end) {
        cerr << "Ошибка: нет стартовых или завершающих джоб!" << endl;
        return false;
    }

    return true;
}

void run_dag() {
    queue<string> q;
    map<string, int> deg = indegree;
    for (auto& kv : deg) {
        if (kv.second == 0) q.push(kv.first);
    }

    while (!q.empty()) {
        string u = q.front(); q.pop();
        cout << "Запуск джобы " << u << ": " << jobs[u].cmd << endl;
        int rc = system(jobs[u].cmd.c_str());
        if (rc != 0) {
            cerr << "Джоба " << u << " завершилась с ошибкой (код " << rc << "). Прерываем DAG!" << endl;
            exit(1);
        }
        cout << "Джоба " << u << " успешно завершена." << endl;

        for (const string& v : adj[u]) {
            if (--deg[v] == 0) q.push(v);
        }
    }
}

int main(int argc, char* argv[]) {
    string cfg = (argc > 1) ? argv[1] : "jobs.txt";
    cout << "Чтение конфига: " << cfg << endl;
    if (!parse_config(cfg)) return 1;

    cout << "Проверка DAG..." << endl;
    if (!validate_dag()) return 1;
    cout << "DAG корректен (нет циклов, одна компонента, есть старт/финиш)." << endl;

    run_dag();

    cout << "Все джобы выполнены успешно." << endl;
    return 0;
}
