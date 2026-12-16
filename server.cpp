#include <bits/stdc++.h>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

struct User {
    string login, password, secret;
};

vector<User> users;

int findUser(const string& login) {
    for (size_t i = 0; i < users.size(); i++)
        if (users[i].login == login) return (int)i;
    return -1;
}

string readFile(const string& name) {
    ifstream f(name, ios::binary);
    stringstream s;
    s << f.rdbuf();
    return s.str();
}

string decode(const string& s) {
    string r;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') r += ' ';
        else if (s[i] == '%' && i + 2 < s.size()) {
            r += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16);
            i += 2;
        } else r += s[i];
    }
    return r;
}

map<string, string> parseForm(const string& body) {
    map<string, string> form;
    stringstream s(body);
    string pair;
    while (getline(s, pair, '&')) {
        size_t eq = pair.find('=');
        if (eq != string::npos) form[pair.substr(0, eq)] = decode(pair.substr(eq + 1));
    }
    return form;
}

string escapeHtml(const string& s) {
    string r;
    for (char c : s) {
        if (c == '<') r += "&lt;";
        else if (c == '>') r += "&gt;";
        else if (c == '&') r += "&amp;";
        else r += c;
    }
    return r;
}

string handle(const string& path, map<string, string>& f, bool& ok) {
    ok = false;
    int i = findUser(f["login"]);
    if (path == "/login") {
        if (i == -1 || users[i].password != f["password"])
            return "Xato: Parol yoki foydalanuvchi nomini qayta tekshirib kuring";
        ok = true;
        return "Kirish Muvaffaqqiyatli.Salom, " + f["login"] + "!";
    }
    if (path == "/register") {
        if (i != -1) return "Xato:Bu foydalanuchi nomi bilan allaqachon ruyxatdan utilgan!";
        if (f["password"].size() < 4) return "Xato:Parol qisqa!";
        users.push_back({f["login"], f["password"], f["secret"]});
        ok = true;
        return "Siz ruyxatdan utdingiz.Endi siz tizimga kira olasiz.";
    }
    if (i == -1) return "Error: User not found!";
    if (users[i].secret != f["secret"]) return "Error: Secret word is incorrect!";
    if (f["password"].size() < 4) return "Error: Password is too short!";
    users[i].password = f["password"];
    ok = true;
    return "Parol muvaffaqqiyatli o'zgartirildi.";
}

void replaceAll(string& s, const string& key, const string& value) {
    size_t p = s.find(key);
    if (p != string::npos) s.replace(p, key.size(), value);
}

void respond(SOCKET client, const string& type, const string& body) {
    string r = "HTTP/1.1 200 OK\r\nContent-Type: " + type + "; charset=utf-8\r\nContent-Length: " +
               to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
    send(client, r.c_str(), (int)r.size(), 0);
}

string readRequest(SOCKET client) {
    string req;
    char buf[2048];
    while (req.size() < 16384) {
        int n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) break;
        req.append(buf, n);
        size_t end = req.find("\r\n\r\n");
        if (end == string::npos) continue;
        size_t p = req.find("Content-Length:");
        size_t length = (p != string::npos && p < end) ? atoi(req.c_str() + p + 15) : 0;
        if (req.size() >= end + 4 + length) break;
    }
    return req;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (::bind(server, (sockaddr*)&addr, sizeof(addr)) != 0 || listen(server, 10) != 0) {
        cerr << "8080-port band" << endl;
        return 1;
    }
    cout << "Brauzerda oching: http://127.0.0.1:8080" << endl;

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;
        DWORD timeout = 2000;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

        string req = readRequest(client), method, path;
        stringstream(req) >> method >> path;

        if (path == "/style.css") {
            respond(client, "text/css", readFile("style.css"));
        } else if (path == "/script.js") {
            respond(client, "text/javascript", readFile("script.js"));
        } else if (!req.empty()) {
            string message, tab = "/login";
            size_t end = req.find("\r\n\r\n");
            if (method == "POST" && end != string::npos) {
                map<string, string> form = parseForm(req.substr(end + 4));
                bool ok;
                string text = handle(path, form, ok);
                message = string("<p class=\"msg ") + (ok ? "ok" : "err") + "\">" + escapeHtml(text) + "</p>";
                tab = path;
            }
            string page = readFile("index.html");
            replaceAll(page, "{{T1}}", tab == "/login" ? "checked" : "");
            replaceAll(page, "{{T2}}", tab == "/register" ? "checked" : "");
            replaceAll(page, "{{T3}}", tab == "/forgot" ? "checked" : "");
            replaceAll(page, "{{MSG}}", message);
            respond(client, "text/html", page);
        }
        closesocket(client);
    }
}