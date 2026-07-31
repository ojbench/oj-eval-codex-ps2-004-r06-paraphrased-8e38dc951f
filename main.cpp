#include <bits/stdc++.h>
using namespace std;

namespace {
constexpr const char *ACCOUNT_FILE = "accounts.db";
constexpr const char *BOOK_FILE = "books.db";
constexpr const char *TRANSACTION_FILE = "transactions.db";
constexpr const char *LOG_FILE = "logs.db";

struct Account {
    string id;
    string password;
    string username;
    int privilege = 0;
    bool deleted = false;
};

struct Book {
    string isbn;
    string name;
    string author;
    vector<string> keywords;
    double price = 0.0;
    int quantity = 0;
};

struct Transaction {
    double income = 0.0;
    double expenditure = 0.0;
};

static string trim(const string &s) {
    size_t left = s.find_first_not_of(' ');
    if (left == string::npos) return "";
    size_t right = s.find_last_not_of(' ');
    return s.substr(left, right - left + 1);
}

static vector<string> tokenize(const string &line) {
    vector<string> tokens;
    string token;
    bool in_quotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            in_quotes = !in_quotes;
            continue;
        }
        if (c == ' ' && !in_quotes) {
            if (!token.empty()) {
                tokens.push_back(token);
                token.clear();
            }
        } else {
            token.push_back(c);
        }
    }
    if (!token.empty()) tokens.push_back(token);
    return tokens;
}

static bool is_visible_ascii(char c) {
    return static_cast<unsigned char>(c) >= 33 && static_cast<unsigned char>(c) <= 126;
}

static bool valid_id(const string &s) {
    if (s.empty() || s.size() > 30) return false;
    for (char c : s) if (!isalnum(static_cast<unsigned char>(c)) && c != '_') return false;
    return true;
}

static bool valid_username(const string &s) {
    if (s.empty() || s.size() > 30) return false;
    for (char c : s) if (!is_visible_ascii(c)) return false;
    return true;
}

static bool valid_isbn(const string &s) {
    if (s.empty() || s.size() > 20) return false;
    for (char c : s) if (!is_visible_ascii(c)) return false;
    return true;
}

static bool valid_text(const string &s) {
    if (s.empty() || s.size() > 60) return false;
    for (char c : s) if (!is_visible_ascii(c) || c == '"') return false;
    return true;
}

static bool parse_int(const string &s, int &value) {
    if (s.empty()) return false;
    long long acc = 0;
    for (char c : s) {
        if (!isdigit(static_cast<unsigned char>(c))) return false;
        acc = acc * 10 + (c - '0');
        if (acc > INT_MAX) return false;
    }
    value = static_cast<int>(acc);
    return true;
}

static bool parse_double(const string &s, double &value) {
    if (s.empty() || s.size() > 13) return false;
    bool dot = false;
    for (char c : s) {
        if (c == '.') {
            if (dot) return false;
            dot = true;
        } else if (!isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    try {
        size_t pos = 0;
        value = stod(s, &pos);
        return pos == s.size();
    } catch (...) {
        return false;
    }
}

static string money(double x) {
    ostringstream out;
    out.setf(ios::fixed);
    out << setprecision(2) << x;
    return out.str();
}

static vector<string> split_keywords(const string &s) {
    vector<string> out;
    string cur;
    for (char c : s) {
        if (c == '|') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    out.push_back(cur);
    return out;
}

static string join_keywords(const vector<string> &keywords) {
    string out;
    for (size_t i = 0; i < keywords.size(); ++i) {
        if (i) out.push_back('|');
        out += keywords[i];
    }
    return out;
}

static vector<string> split_tab(const string &line) {
    vector<string> fields;
    string cur;
    for (char c : line) {
        if (c == '\t') {
            fields.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    fields.push_back(cur);
    return fields;
}

class System {
public:
    void run() {
        ios::sync_with_stdio(false);
        cin.tie(nullptr);
        load_all();
        string line;
        while (getline(cin, line)) {
            line = trim(line);
            if (line.empty()) continue;
            auto tokens = tokenize(line);
            if (tokens.empty()) continue;
            if (tokens[0] == "quit" || tokens[0] == "exit") {
                save_all();
                return;
            }
            execute(tokens);
        }
        save_all();
    }

private:
    map<string, Account> accounts;
    map<string, Book> books;
    vector<Transaction> transactions;
    vector<string> logs;
    vector<string> employee_logs;
    vector<string> login_stack;
    string current_selected;

    Account *current_account() {
        if (login_stack.empty()) return nullptr;
        auto it = accounts.find(login_stack.back());
        if (it == accounts.end() || it->second.deleted) return nullptr;
        return &it->second;
    }

    int current_privilege() {
        auto *acc = current_account();
        return acc ? acc->privilege : 0;
    }

    bool is_logged_in(const string &id) const {
        return find(login_stack.begin(), login_stack.end(), id) != login_stack.end();
    }

    static string quote_safe(const string &s) {
        return s;
    }

    void set_current_selection() {
        if (!current_account()) current_selected.clear();
    }

    void save_selection() {
    }

    void push_log(const string &entry) {
        logs.push_back(entry);
    }

    void push_employee_log(const string &entry) {
        employee_logs.push_back(entry);
    }

    void save_all() {
        {
            ofstream out(ACCOUNT_FILE, ios::trunc);
            for (const auto &[id, acc] : accounts) {
                out << acc.id << '\t' << acc.password << '\t' << acc.username << '\t' << acc.privilege << '\t' << acc.deleted << '\n';
            }
        }
        {
            ofstream out(BOOK_FILE, ios::trunc);
            for (const auto &[isbn, book] : books) {
                out << book.isbn << '\t' << book.name << '\t' << book.author << '\t' << join_keywords(book.keywords) << '\t' << money(book.price) << '\t' << book.quantity << '\n';
            }
        }
        {
            ofstream out(TRANSACTION_FILE, ios::trunc);
            for (const auto &tx : transactions) out << money(tx.income) << '\t' << money(tx.expenditure) << '\n';
        }
        {
            ofstream out(LOG_FILE, ios::trunc);
            for (const auto &s : logs) out << s << '\n';
            out << "---EMPLOYEE---\n";
            for (const auto &s : employee_logs) out << s << '\n';
        }
    }

    void load_all() {
        accounts.clear(); books.clear(); transactions.clear(); logs.clear(); employee_logs.clear(); login_stack.clear(); current_selected.clear();
        ifstream in_acc(ACCOUNT_FILE);
        if (in_acc) {
            string line;
            while (getline(in_acc, line)) {
                auto f = split_tab(line);
                if (f.size() != 5) continue;
                Account acc;
                acc.id = f[0]; acc.password = f[1]; acc.username = f[2];
                parse_int(f[3], acc.privilege);
                acc.deleted = (f[4] == "1");
                if (!acc.id.empty()) accounts[acc.id] = acc;
            }
        }
        if (accounts.empty()) accounts["root"] = {"root", "sjtu", "root", 7, false};
        ifstream in_book(BOOK_FILE);
        if (in_book) {
            string line;
            while (getline(in_book, line)) {
                auto f = split_tab(line);
                if (f.size() != 6) continue;
                Book b;
                b.isbn = f[0]; b.name = f[1]; b.author = f[2];
                if (!f[3].empty()) b.keywords = split_keywords(f[3]);
                parse_double(f[4], b.price);
                parse_int(f[5], b.quantity);
                if (!b.isbn.empty()) books[b.isbn] = b;
            }
        }
        ifstream in_tx(TRANSACTION_FILE);
        if (in_tx) {
            string line;
            while (getline(in_tx, line)) {
                auto f = split_tab(line);
                if (f.size() != 2) continue;
                Transaction tx;
                parse_double(f[0], tx.income);
                parse_double(f[1], tx.expenditure);
                transactions.push_back(tx);
            }
        }
        ifstream in_log(LOG_FILE);
        if (in_log) {
            string line;
            bool employee = false;
            while (getline(in_log, line)) {
                if (line == "---EMPLOYEE---") { employee = true; continue; }
                (employee ? employee_logs : logs).push_back(line);
            }
        }
    }

    void fail() {
        cout << "Invalid\n";
    }

    bool require_login_with_privilege(int need) {
        auto *acc = current_account();
        return acc && acc->privilege >= need;
    }

    void execute(const vector<string> &t) {
        const string &cmd = t[0];
        if (cmd == "su") handle_su(t);
        else if (cmd == "logout") handle_logout(t);
        else if (cmd == "register") handle_register(t);
        else if (cmd == "passwd") handle_passwd(t);
        else if (cmd == "useradd") handle_useradd(t);
        else if (cmd == "delete") handle_delete(t);
        else if (cmd == "show") handle_show(t);
        else if (cmd == "buy") handle_buy(t);
        else if (cmd == "select") handle_select(t);
        else if (cmd == "modify") handle_modify(t);
        else if (cmd == "import") handle_import(t);
        else if (cmd == "report") handle_report(t);
        else if (cmd == "log") handle_log(t);
        else fail();
    }

    void handle_su(const vector<string> &t) {
        if (!(t.size() == 2 || t.size() == 3) || !valid_id(t[1])) return fail();
        auto it = accounts.find(t[1]);
        if (it == accounts.end() || it->second.deleted) return fail();
        if (t.size() == 3) {
            if (it->second.password != t[2]) return fail();
        } else {
            auto *cur = current_account();
            if (!cur || cur->privilege <= it->second.privilege) return fail();
        }
        save_selection();
        login_stack.push_back(it->first);
        current_selected.clear();
        set_current_selection();
        push_log("su " + it->first);
    }

    void handle_logout(const vector<string> &t) {
        if (t.size() != 1 || login_stack.empty()) return fail();
        push_log("logout");
        save_selection();
        login_stack.pop_back();
        current_selected.clear();
    }

    void handle_register(const vector<string> &t) {
        if (t.size() != 4 || !valid_id(t[1]) || !valid_id(t[2]) || !valid_username(t[3])) return fail();
        if (accounts.count(t[1]) && !accounts[t[1]].deleted) return fail();
        accounts[t[1]] = {t[1], t[2], t[3], 1, false};
        push_log("register " + t[1]);
    }

    void handle_passwd(const vector<string> &t) {
        if (!(t.size() == 3 || t.size() == 4) || !valid_id(t[1]) || !valid_id(t.back())) return fail();
        auto it = accounts.find(t[1]);
        if (it == accounts.end() || it->second.deleted) return fail();
        if (t.size() == 3) {
            auto *cur = current_account();
            if (!cur || cur->privilege != 7) return fail();
            it->second.password = t[2];
        } else {
            auto *cur = current_account();
            if (!cur || cur->privilege != 7) {
                if (it->second.password != t[2]) return fail();
            }
            it->second.password = t[3];
        }
        push_log("passwd " + t[1]);
    }

    void handle_useradd(const vector<string> &t) {
        if (t.size() != 5 || !valid_id(t[1]) || !valid_id(t[2]) || !valid_username(t[4])) return fail();
        int privilege = 0;
        if (!parse_int(t[3], privilege) || (privilege != 1 && privilege != 3 && privilege != 7)) return fail();
        auto *cur = current_account();
        if (!cur || cur->privilege <= privilege) return fail();
        if (accounts.count(t[1]) && !accounts[t[1]].deleted) return fail();
        accounts[t[1]] = {t[1], t[2], t[4], privilege, false};
        push_log("useradd " + t[1]);
    }

    void handle_delete(const vector<string> &t) {
        if (t.size() != 2 || !valid_id(t[1]) || !require_login_with_privilege(7)) return fail();
        auto it = accounts.find(t[1]);
        if (it == accounts.end() || it->second.deleted || t[1] == "root" || is_logged_in(t[1])) return fail();
        it->second.deleted = true;
        push_log("delete " + t[1]);
    }

    void print_book(const Book &b) {
        cout << b.isbn << '\t' << b.name << '\t' << b.author << '\t' << join_keywords(b.keywords) << '\t' << money(b.price) << '\t' << b.quantity << '\n';
    }

    void handle_show(const vector<string> &t) {
        if (!require_login_with_privilege(1)) return fail();
        if (t.size() >= 2 && t[1] == "finance") {
            if (!require_login_with_privilege(7)) return fail();
            if (t.size() > 3) return fail();
            int count = -1;
            if (t.size() == 3) {
                if (!parse_int(t[2], count) || count < 0) return fail();
            }
            double income = 0.0, expenditure = 0.0;
            if (count == 0) {
                cout << '\n';
                return;
            }
            if (count == -1) {
                for (const auto &tx : transactions) {
                    income += tx.income;
                    expenditure += tx.expenditure;
                }
            } else {
                if (count > static_cast<int>(transactions.size())) return fail();
                for (int i = static_cast<int>(transactions.size()) - count; i < static_cast<int>(transactions.size()); ++i) {
                    income += transactions[i].income;
                    expenditure += transactions[i].expenditure;
                }
            }
            cout << "+ " << money(income) << " - " << money(expenditure) << '\n';
            return;
        }
        if (t.size() == 1) {
            for (const auto &[isbn, book] : books) print_book(book);
            if (books.empty()) cout << '\n';
            return;
        }
        if (t.size() != 2) return fail();
        const string &arg = t[1];
        vector<const Book *> matched;
        if (arg.rfind("-ISBN=", 0) == 0) {
            string value = arg.substr(6);
            auto it = books.find(value);
            if (it != books.end()) matched.push_back(&it->second);
        } else if (arg.rfind("-name=", 0) == 0) {
            string value = arg.substr(6);
            if (!valid_text(value)) return fail();
            for (const auto &[isbn, book] : books) if (book.name == value) matched.push_back(&book);
        } else if (arg.rfind("-author=", 0) == 0) {
            string value = arg.substr(8);
            if (!valid_text(value)) return fail();
            for (const auto &[isbn, book] : books) if (book.author == value) matched.push_back(&book);
        } else if (arg.rfind("-keyword=", 0) == 0) {
            string value = arg.substr(9);
            if (!valid_text(value) || value.find('|') != string::npos) return fail();
            for (const auto &[isbn, book] : books) {
                if (find(book.keywords.begin(), book.keywords.end(), value) != book.keywords.end()) matched.push_back(&book);
            }
        } else {
            return fail();
        }
        sort(matched.begin(), matched.end(), [](const Book *a, const Book *b) { return a->isbn < b->isbn; });
        if (matched.empty()) {
            cout << '\n';
            return;
        }
        for (const auto *book : matched) print_book(*book);
    }

    void handle_buy(const vector<string> &t) {
        if (t.size() != 3 || !valid_isbn(t[1]) || !require_login_with_privilege(1)) return fail();
        int quantity = 0;
        if (!parse_int(t[2], quantity) || quantity <= 0) return fail();
        auto it = books.find(t[1]);
        if (it == books.end() || it->second.quantity < quantity) return fail();
        double total = it->second.price * quantity;
        it->second.quantity -= quantity;
        transactions.push_back({total, 0.0});
        cout << money(total) << '\n';
    }

    void handle_select(const vector<string> &t) {
        if (t.size() != 2 || !valid_isbn(t[1]) || !require_login_with_privilege(3)) return fail();
        if (!books.count(t[1])) books[t[1]].isbn = t[1];
        current_selected = t[1];
        push_employee_log("select " + t[1]);
    }

    bool apply_modify(Book &book, const string &key, const string &value) {
        if (key == "ISBN") {
            if (!valid_isbn(value) || value == book.isbn) return false;
            if (books.count(value)) return false;
            auto node = books.extract(book.isbn);
            node.key() = value;
            node.mapped().isbn = value;
            books.insert(move(node));
            current_selected = value;
            return true;
        }
        if (key == "name") {
            if (!valid_text(value)) return false;
            book.name = value;
            return true;
        }
        if (key == "author") {
            if (!valid_text(value)) return false;
            book.author = value;
            return true;
        }
        if (key == "keyword") {
            if (!valid_text(value)) return false;
            auto ks = split_keywords(value);
            set<string> uniq(ks.begin(), ks.end());
            if (uniq.size() != ks.size()) return false;
            book.keywords = move(ks);
            return true;
        }
        if (key == "price") {
            double price = 0.0;
            if (!parse_double(value, price)) return false;
            book.price = price;
            return true;
        }
        return false;
    }

    void handle_modify(const vector<string> &t) {
        if (t.size() < 2 || !require_login_with_privilege(3) || current_selected.empty()) return fail();
        vector<pair<string, string>> ops;
        set<string> seen;
        for (size_t i = 1; i < t.size(); ++i) {
            auto pos = t[i].find('=');
            if (pos == string::npos || pos < 2 || t[i][0] != '-') return fail();
            string key = t[i].substr(1, pos - 1);
            string value = t[i].substr(pos + 1);
            if (seen.count(key)) return fail();
            if (key == "name" || key == "author" || key == "keyword") {
                if (value.empty()) return fail();
            }
            seen.insert(key);
            ops.push_back({key, value});
        }
        auto it = books.find(current_selected);
        if (it == books.end()) return fail();
        for (const auto &[key, value] : ops) {
            if (!apply_modify(it->second, key, value)) return fail();
            if (key == "ISBN") {
                it = books.find(current_selected);
                if (it == books.end()) return fail();
            }
        }
        push_employee_log("modify " + books[current_selected].isbn);
    }

    void handle_import(const vector<string> &t) {
        if (t.size() != 3 || !require_login_with_privilege(3) || current_selected.empty()) return fail();
        int quantity = 0;
        double total_cost = 0.0;
        if (!parse_int(t[1], quantity) || quantity <= 0 || !parse_double(t[2], total_cost) || total_cost <= 0) return fail();
        auto it = books.find(current_selected);
        if (it == books.end()) return fail();
        it->second.quantity += quantity;
        transactions.push_back({0.0, total_cost});
        push_employee_log("import " + current_selected);
    }

    void handle_report(const vector<string> &t) {
        if (!require_login_with_privilege(7) || t.size() != 2) return fail();
        if (t[1] == "finance") {
            double income = 0.0, expenditure = 0.0;
            for (const auto &tx : transactions) {
                income += tx.income;
                expenditure += tx.expenditure;
            }
            cout << "Finance Report\n";
            cout << "Income " << money(income) << '\n';
            cout << "Expenditure " << money(expenditure) << '\n';
        } else if (t[1] == "employee") {
            cout << "Employee Report\n";
            for (const auto &s : employee_logs) cout << s << '\n';
        } else {
            fail();
        }
    }

    void handle_log(const vector<string> &t) {
        if (t.size() != 1 || !require_login_with_privilege(7)) return fail();
        cout << "Logs\n";
        for (const auto &s : logs) cout << s << '\n';
    }
};
} // namespace

int main() {
    System system;
    system.run();
    return 0;
}
