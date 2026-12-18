#include <iostream>
#include <string>
#include <map>
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <poll.h>
#include <signal.h>

using namespace std;

const char* SERVER_FIFO = "/tmp/battleship_server_fifo";
const int FIELD_SIZE = 5;

struct Client {
    string login;
    string fifo_path;
    int fd;
    bool in_game;
};

map<string, Client> clients;
map<string, string> pending_invites;
bool game_active = false;
string p1, p2;
int ship_x[2], ship_y[2];
int turn = 0;

void send_msg(const string& login, const string& msg) {
    auto it = clients.find(login);
    if (it == clients.end()) return;
    string data = msg + "\n";
    write(it->second.fd, data.c_str(), data.size());
}

void remove_client(const string& login) {
    auto it = clients.find(login);
    if (it != clients.end()) {
        close(it->second.fd);
        clients.erase(it);
    }
}

void handle_message(const string& line) {
    stringstream ss(line);
    string cmd;
    ss >> cmd;

    if (cmd == "LOGIN") {
        string login;
        ss >> login;
        if (clients.count(login)) return;
        string path = "/tmp/battleship_" + login + "_fifo";
        int fd = open(path.c_str(), O_WRONLY);
        if (fd < 0) return;
        clients[login] = {login, path, fd, false};
        send_msg(login, "WELCOME " + login);
    }
    else if (cmd == "INVITE") {
        string from, to;
        ss >> from >> to;
        if (!clients.count(from)) return;
        if (!clients.count(to)) {
            send_msg(from, "ERROR user_offline");
            return;
        }
        if (clients[from].in_game || clients[to].in_game) {
            send_msg(from, "ERROR in_game");
            return;
        }
        pending_invites[from] = to;
        send_msg(to, "INVITE_FROM " + from);
    }
    else if (cmd == "ACCEPT") {
        string login;
        ss >> login;
        string from;
        for (auto& p : pending_invites) {
            if (p.second == login) { from = p.first; break; }
        }
        if (from.empty()) {
            send_msg(login, "ERROR no_invite");
            return;
        }
        pending_invites.erase(from);
        game_active = true;
        p1 = from;
        p2 = login;
        ship_x[0] = rand() % FIELD_SIZE + 1;
        ship_y[0] = rand() % FIELD_SIZE + 1;
        ship_x[1] = rand() % FIELD_SIZE + 1;
        ship_y[1] = rand() % FIELD_SIZE + 1;
        turn = 0;
        clients[p1].in_game = true;
        clients[p2].in_game = true;
        send_msg(p1, "GAME_START " + p2);
        send_msg(p2, "GAME_START " + p1);
        send_msg(p1, "YOUR_TURN");
        send_msg(p2, "WAIT_TURN");
    }
    else if (cmd == "DECLINE") {
        string login;
        ss >> login;
        string from;
        for (auto& p : pending_invites) {
            if (p.second == login) { from = p.first; break; }
        }
        if (from.empty()) return;
        pending_invites.erase(from);
        send_msg(from, "DECLINED " + login);
    }
    else if (cmd == "SHOT") {
        string login;
        int x, y;
        ss >> login >> x >> y;
        if (!game_active) {
            send_msg(login, "ERROR no_game");
            return;
        }
        if (login != p1 && login != p2) return;
        int player_idx = (login == p1) ? 0 : 1;
        if (turn != player_idx) {
            send_msg(login, "ERROR not_your_turn");
            return;
        }
        if (x < 1 || x > FIELD_SIZE || y < 1 || y > FIELD_SIZE) {
            send_msg(login, "ERROR bad_coords");
            return;
        }
        int opp_idx = 1 - player_idx;
        string opp_login = (opp_idx == 0) ? p1 : p2;
        bool hit = (x == ship_x[opp_idx] && y == ship_y[opp_idx]);
        string result = "SHOT_RESULT " + to_string(x) + " " + to_string(y) + (hit ? " HIT" : " MISS");
        send_msg(p1, result);
        send_msg(p2, result);
        if (hit) {
            send_msg(login, "WIN");
            send_msg(opp_login, "LOSE");
            game_active = false;
            clients[p1].in_game = false;
            clients[p2].in_game = false;
        } else {
            turn = opp_idx;
            send_msg(opp_login, "YOUR_TURN");
            send_msg(login, "WAIT_TURN");
        }
    }
    else if (cmd == "QUIT") {
        string login;
        ss >> login;
        if (game_active && (login == p1 || login == p2)) {
            string opp = (login == p1) ? p2 : p1;
            send_msg(opp, "OPPONENT_LEFT");
            game_active = false;
        }
        remove_client(login);
    }
}

int main() {
    signal(SIGPIPE, SIG_IGN);
    srand(time(NULL));
    unlink(SERVER_FIFO);
    if (mkfifo(SERVER_FIFO, 0666) != 0) {
        perror("mkfifo");
        return 1;
    }
    int server_fd = open(SERVER_FIFO, O_RDWR | O_NONBLOCK);
    if (server_fd < 0) {
        perror("open");
        return 1;
    }
    cout << "Server started. FIFO: " << SERVER_FIFO << endl;
    string buf;
    while (true) {
        struct pollfd pfd;
        pfd.fd = server_fd;
        pfd.events = POLLIN;
        int ret = poll(&pfd, 1, -1);
        if (ret > 0 && (pfd.revents & POLLIN)) {
            char tmp[1024];
            int n = read(server_fd, tmp, sizeof(tmp));
            if (n > 0) {
                buf.append(tmp, n);
                size_t pos;
                while ((pos = buf.find('\n')) != string::npos) {
                    string line = buf.substr(0, pos);
                    buf.erase(0, pos + 1);
                    if (!line.empty()) handle_message(line);
                }
            }
        }
    }
    return 0;
}
