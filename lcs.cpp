#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>
#include <cstdlib>
using namespace std;
using Reloj = chrono::steady_clock;

int lcsqIngenua(const string& a, const string& b, int i, int j) {
    if (i == 0 || j == 0) return 0;
    if (a[i - 1] == b[j - 1]) return 1 + lcsqIngenua(a, b, i - 1, j - 1);
    return max(lcsqIngenua(a, b, i - 1, j), lcsqIngenua(a, b, i, j - 1));
}

int lcsqMemo(const string& a, const string& b, int i, int j, vector<vector<int>>& memo) {
    if (i == 0 || j == 0) return 0;
    int& r = memo[i][j];
    if (r != -1) return r;
    if (a[i - 1] == b[j - 1]) return r = 1 + lcsqMemo(a, b, i - 1, j - 1, memo);
    return r = max(lcsqMemo(a, b, i - 1, j, memo), lcsqMemo(a, b, i, j - 1, memo));
}

int lcsqTab(const string& a, const string& b, string& resultado) {
    int m = a.size(), n = b.size();
    vector<vector<int>> dp(m + 1, vector<int>(n + 1, 0));
    for (int i = 1; i <= m; i++) {
        for (int j = 1; j <= n; j++) {
            if (a[i - 1] == b[j - 1]) dp[i][j] = 1 + dp[i - 1][j - 1];
            else dp[i][j] = max(dp[i - 1][j], dp[i][j - 1]);
        }
    }
    resultado.clear();
    int i = m, j = n;
    while (i > 0 && j > 0) {
        if (a[i - 1] == b[j - 1]) { resultado += a[i - 1]; i--; j--; }
        else if (dp[i - 1][j] >= dp[i][j - 1]) i--;
        else j--;
    }
    reverse(resultado.begin(), resultado.end());
    return dp[m][n];
}

int sufijoIngenuo(const string& a, const string& b, int i, int j) {
    if (i == 0 || j == 0 || a[i - 1] != b[j - 1]) return 0;
    return 1 + sufijoIngenuo(a, b, i - 1, j - 1);
}

int lcsIngenua(const string& a, const string& b) {
    int mejor = 0;
    for (int i = 1; i <= (int)a.size(); i++) {
        for (int j = 1; j <= (int)b.size(); j++) mejor = max(mejor, sufijoIngenuo(a, b, i, j));
    }
    return mejor;
}

int sufijoMemo(const string& a, const string& b, int i, int j, vector<vector<int>>& memo) {
    if (i == 0 || j == 0 || a[i - 1] != b[j - 1]) return 0;
    int& r = memo[i][j];
    if (r != -1) return r;
    return r = 1 + sufijoMemo(a, b, i - 1, j - 1, memo);
}

int lcsMemo(const string& a, const string& b) {
    vector<vector<int>> memo(a.size() + 1, vector<int>(b.size() + 1, -1));
    int mejor = 0;
    for (int i = 1; i <= (int)a.size(); i++) {
        for (int j = 1; j <= (int)b.size(); j++) mejor = max(mejor, sufijoMemo(a, b, i, j, memo));
    }
    return mejor;
}

int lcsTab(const string& a, const string& b, string& resultado) {
    int m = a.size(), n = b.size(), mejor = 0, fin = 0;
    vector<vector<int>> dp(m + 1, vector<int>(n + 1, 0));
    for (int i = 1; i <= m; i++) {
        for (int j = 1; j <= n; j++) {
            if (a[i - 1] == b[j - 1]) {
                dp[i][j] = 1 + dp[i - 1][j - 1];
                if (dp[i][j] > mejor) { mejor = dp[i][j]; fin = i; }
            }
        }
    }
    resultado = a.substr(fin - mejor, mejor);
    return mejor;
}

double medir(auto f) {
    auto t0 = Reloj::now();
    f();
    return chrono::duration<double, milli>(Reloj::now() - t0).count();
}

string aleatoria(int n, int alfabeto) {
    string s(n, 'A');
    for (char& c : s) c = 'A' + rand() % alfabeto;
    return s;
}

int main() {
    string a = "ABCBDAB", b = "BDCABA", sq, sc;
    vector<vector<int>> memo(a.size() + 1, vector<int>(b.size() + 1, -1));
    cout << "LCSq ingenua: " << lcsqIngenua(a, b, a.size(), b.size()) << "\n";
    cout << "LCSq memoizacion: " << lcsqMemo(a, b, a.size(), b.size(), memo) << "\n";
    cout << "LCSq tabulacion: " << lcsqTab(a, b, sq) << " (" << sq << ")\n";
    cout << "LCS ingenua: " << lcsIngenua(a, b) << "\n";
    cout << "LCS memoizacion: " << lcsMemo(a, b) << "\n";
    cout << "LCS tabulacion: " << lcsTab(a, b, sc) << " (" << sc << ")\n";

    srand(11);
    for (int n : {12, 16, 20}) {
        string x = aleatoria(n, 4), y = aleatoria(n, 4), r;
        vector<vector<int>> mm(n + 1, vector<int>(n + 1, -1));
        int p = 0, q = 0, s = 0;
        double t1 = medir([&] { p = lcsqIngenua(x, y, n, n); });
        double t2 = medir([&] { q = lcsqMemo(x, y, n, n, mm); });
        double t3 = medir([&] { s = lcsqTab(x, y, r); });
        cout << "LCSq n=" << n << " resultado=" << p << "/" << q << "/" << s
             << " ingenua=" << t1 << " ms memo=" << t2 << " ms tab=" << t3 << " ms\n";
    }
    for (int n : {200, 1000, 3000}) {
        string x = aleatoria(n, 4), y = aleatoria(n, 4), r;
        int p = 0, q = 0, s = 0;
        double t1 = medir([&] { p = lcsIngenua(x, y); });
        double t2 = medir([&] { q = lcsMemo(x, y); });
        double t3 = medir([&] { s = lcsTab(x, y, r); });
        cout << "LCS n=" << n << " resultado=" << p << "/" << q << "/" << s
             << " ingenua=" << t1 << " ms memo=" << t2 << " ms tab=" << t3 << " ms\n";
    }
}
