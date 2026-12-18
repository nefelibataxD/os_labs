#include <iostream>
#include <string>
#include <sstream>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <poll.h>

using namespace std;

const char* SERVER_FIFO = "/tmp/battleship_server_fifo";

int main() {
    string login;
    cout << "Введите логин: ";
    cin >> login;
    string fifo_path = "/tmp/battleship_" + login + "_fifo";
    unlink(fifo_path.c_str());
    if (mkfifo(fifo_path.c_str(), 0666) != 0) {
        perror("mkfifo");
        return 1;
    }
    int fifo_fd = open(fifo_path.c_str(), O_RDONLY | O_NONBLOCK);
    if (fifo_fd < 0) {
        perror("open fifo");
        return 1;
    }
    if (access(SERVER_FIFO, F_OK) != 0) {
        cout << "Сервер не запущен. Запустите server." << endl;
        return 1;
    }
    int server_fd = open(SERVER_FIFO, O_WRONLY);
    if (server_fd < 0) {
        perror("open server fifo");
        return 1;
    }
    string login_msg = "LOGIN " + login + "\n";
    write(server_fd, login_msg.c_str(), login_msg.size());
    cout << "Подключено как " << login << ". Команды: invite <login>, accept, decline, shot <x> <y>, quit" << endl;
    string stdin_buf, fifo_buf;
    while (true) {
        struct pollfd fds[2];
        fds[0].fd = STDIN_FILENO;
        fds[0].events = POLLIN;
        fds[1].fd = fifo_fd;
        fds[1].events = POLLIN;
        int ret = poll(fds, 2, 100);
        if (ret > 0) {
            if (fds[0].revents & POLLIN) {
                char buf[256];
                int n = read(STDIN_FILENO, buf, sizeof(buf));
                if (n > 0) {
                    stdin_buf.append(buf, n);
                    size_t pos;
                    while ((pos = stdin_buf.find('\n')) != string::npos) {
                        string line = stdin_buf.substr(0, pos);
                        stdin_buf.erase(0, pos + 1);
                        if (line.empty()) continue;
                        stringstream ss(line);
                        string cmd;
                        ss >> cmd;
                        if (cmd == "invite") {
                            string target;
                            ss >> target;
                            string msg = "INVITE " + login + " " + target + "\n";
                            write(server_fd, msg.c_str(), msg.size());
                        } else if (cmd == "accept") {
                            string msg = "ACCEPT " + login + "\n";
                            write(server_fd, msg.c_str(), msg.size());
                        } else if (cmd == "decline") {
                            string msg = "DECLINE " + login + "\n";
                            write(server_fd, msg.c_str(), msg.size());
                        } else if (cmd == "shot") {
                            int x, y;
                            ss >> x >> y;
                            string msg = "SHOT " + login + " " + to_string(x) + " " + to_string(y) + "\n";
                            write(server_fd, msg.c_str(), msg.size());
                        } else if (cmd == "quit") {
                            string msg = "QUIT " + login + "\n";
                            write(server_fd, msg.c_str(), msg.size());
                            close(server_fd);
                            close(fifo_fd);
                            unlink(fifo_path.c_str());
                            return 0;
                        } else {
                            cout << "Неизвестная команда" << endl;
                        }
                    }
                }
            }
            if (fds[1].revents & POLLIN) {
                char buf[1024];
                int n = read(fifo_fd, buf, sizeof(buf));
                if (n > 0) {
                    fifo_buf.append(buf, n);
                    size_t pos;
                    while ((pos = fifo_buf.find('\n')) != string::npos) {
                        string line = fifo_buf.substr(0, pos);
                        fifo_buf.erase(0, pos + 1);
                        cout << line << endl;
                        if (line.find("INVITE_FROM") == 0) {
                            cout << "Введите accept или decline" << endl;
                        } else if (line == "YOUR_TURN") {
                            cout << "Ваш ход. Введите shot x y" << endl;
                        } else if (line == "WAIT_TURN") {
                            cout << "Ход соперника. Ждите." << endl;
                        } else if (line == "WIN") {
                            cout << "Вы победили!" << endl;
                        } else if (line == "LOSE") {
                            cout << "Вы проиграли." << endl;
                        } else if (line == "OPPONENT_LEFT") {
                            cout << "Соперник вышел." << endl;
                        }
                    }
                }
            }
        }
    }
    return 0;
}
