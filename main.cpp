#include <iostream>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <vector>
#include <string>
#include <chrono>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;
using namespace chrono;

bool digit(char c) { return c >= '0' && c <= '9'; }
bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
char lowerLetter(char c) {
    if (c >= 'A' && c <= 'Z') return c + ('a' - 'A');
    return c;
}
char upperLetter(char c) {
    if (c >= 'a' && c <= 'z') return c - ('a' - 'A');
    return c;
}
bool spaceChar(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
bool mark(char c) {
    return c == '.' || c == ',' || c == '!' || c == '?' || c == ':' || c == ';' || c == '-';
}

bool isEllipsis(const string &s, int i) {
    return i + 2 < (int)s.size() && (unsigned char)s[i] == 0xE2 &&
           (unsigned char)s[i+1] == 0x80 && (unsigned char)s[i+2] == 0xA6;
}

string capitalize(string s, bool fixRest) {
    bool first = true;
    for (char &c : s) {
        if (letter(c)) {
            if (first) c = upperLetter(c);
            else if (fixRest) c = lowerLetter(c);
            first = false;
        }
    }
    return s;
}

bool parse(const string &s, vector<string> &words, string &edited) {
    int n = (int)s.size();
    while (n > 0 && spaceChar(s[n-1])) n--;
    bool endsWithEllipsis = n >= 3 && isEllipsis(s, n-3);
    if (n == 0 || (s[n-1] != '.' && !endsWithEllipsis)) return false;
    int i = 0;
    while (i < n) {
        if (spaceChar(s[i])) {
            i++;
            continue;
        }
        if (letter(s[i]) || digit(s[i])) {
            string w;
            while (i < n && (letter(s[i]) || digit(s[i]))) w += s[i++];
            if (w.size() > 10 || words.size() == 50) return false;
            words.push_back(w);
            if (edited.size()) edited += ' ';
            edited += capitalize(w, true);
        } else if (mark(s[i]) || isEllipsis(s, i)) {
            char lastMark = s[i];
            int dots = 0;
            string ellipsis;
            while (i < n) {
                if (spaceChar(s[i])) {
                    dots = 0;
                    i++;
                    continue;
                }
                if (isEllipsis(s, i)) {
                    ellipsis = "…";
                    i += 3;
                    dots = 0;
                    continue;
                }
                if (!mark(s[i])) break;
                lastMark = s[i];
                if (s[i] == '.') dots++;
                else dots = 0;
                if (dots >= 3) ellipsis = "...";
                i++;
            }
            if (ellipsis.size()) edited += ellipsis;
            else edited += lastMark;
        } else return false;
    }
    return words.size() > 0;
}

bool testParse() {
    struct Test {
        string input, expected;
        int wordCount = 2;
    };
    Test tests[] = {
        {"word?! word2.", "Word! Word2."},
        {"word!? word2.", "Word? Word2."},
        {"word,, word2.", "Word, Word2."},
        {"word,. word2.", "Word. Word2."},
        {"word   word2 ,.", "Word Word2."},
        {"word... word2.", "Word... Word2."},
        {"word?....!word2.", "Word... Word2."},
        {"word!…? word2.", "Word… Word2."},
        {"word! ? word2.", "Word? Word2."},
        {"word?  ! word2.", "Word! Word2."},
        {"word ... ? word2.", "Word... Word2."},
        {"word ! … , word2.", "Word… Word2."},
        {"abc, .", "Abc.", 1},
        {"abc! .", "Abc.", 1},
        {"word...", "Word...", 1},
        {"word…", "Word…", 1},
        {"word …  ", "Word…", 1}
    };
    for (const Test &test : tests) {
        vector<string> words;
        string edited;
        if (!parse(test.input, words, edited)) return false;
        if (edited != test.expected || (int)words.size() != test.wordCount) return false;
    }
    return true;
}

int compareWords(const string &a, const string &b) {
    for (size_t i = 0; i < a.size() && i < b.size(); i++) {
        int d = lowerLetter(a[i]) - lowerLetter(b[i]);
        if (d != 0) return d;
    }
    return (int)a.size() - (int)b.size();
}

vector<string> sortWords(const vector<string> &words) {
    int n = (int)words.size();
    vector<string> sorted = words;
    for (int i = 1; i < n; i++) {
        string key = sorted[i];
        int j = i;
        while (j > 0 && compareWords(sorted[j-1], key) > 0) {
            sorted[j] = sorted[j-1];
            j--;
        }
        sorted[j] = key;
    }
    return sorted;
}

void printGroups(const vector<string> &words) {
    string letters, numbers, mixed, repeats, firstRepeats;
    for (string w : words) {
        int count[26] = {};
        int first = -1;
        bool hasDigit = false, repeated = false;
        for (char c : w) {
            if (digit(c)) hasDigit = true;
            else {
                int k = lowerLetter(c) - 'a';
                if (first == -1) first = k;
                count[k]++;
                if (count[k] > 1) repeated = true;
            }
        }
        if (!hasDigit) letters += w + " ";
        else if (first == -1) numbers += w + " ";
        else mixed += w + " ";
        if (repeated) repeats += w + " ";
        if (first >= 0 && count[first] > 1) firstRepeats += w + " ";
    }
    cout << "\n3.3. Без цифр\n" << (letters.size() ? letters : "нет")
         << "\n3.4. Есть повторяющиеся буквы\n" << (repeats.size() ? repeats : "нет")
         << "\n3.5. Повторяется первая буква\n" << (firstRepeats.size() ? firstRepeats : "нет")
         << "\n3.6. Буквы, затем числа, затем смешанные слова\n" << letters << numbers << mixed << '\n';
}

vector<string> removeChars(const vector<string> &words, const string &removeSet) {
    vector<string> cleaned;
    for (string w : words) {
        string result;
        for (char c : w) {
            bool eraseChar = false;
            for (char x : removeSet)
                if (lowerLetter(x) == lowerLetter(c)) eraseChar = true;
            if (!eraseChar) result += c;
        }
        cleaned.push_back(result);
    }
    return cleaned;
}

void printTransformations(const vector<string> &words) {
    cout << "\n4.4. Замена цифр от 1 до 9\n";
    for (string w : words) {
        for (char &c : w)
            if (c >= '1' && c <= '9') c = 'a' + (c - '1');
        cout << w << ' ';
    }
    cout << "\n4.5. Цифры в конце\n";
    for (string w : words) {
        for (char c : w) if (letter(c)) cout << c;
        for (char c : w) if (digit(c)) cout << c;
        cout << ' ';
    }
    cout << "\n4.6. Слова по вертикали\n";
    for (string w : words) {
        for (char c : w) cout << c << '\n';
        cout << '\n';
    }
    cout << "4.7. Слова по колонкам\n";
    int cols = 2;
    if (words.size() > 6) cols = 3;
    for (int i = 0; i < (int)words.size(); i++) {
        cout << right << setw(12) << words[i];
        if ((i+1) % cols == 0) cout << '\n';
    }
    cout << '\n';
}

void uniqueWords(const vector<string> &words) {
    cout << "\nИндивидуальное задание. Удаление дубликатов\n";
    for (int i = 0; i < (int)words.size(); i++) {
        bool seen = false;
        for (int j = 0; j < i; j++) {
            if (compareWords(words[i], words[j]) == 0) {
                seen = true;
                break;
            }
        }
        if (!seen) {
            if (i > 0) cout << ' ';
            cout << words[i];
        }
    }
    cout << ".\n";
}

vector<int> naive(const string &s, const string &p) {
    int n = (int)s.size(), m = (int)p.size();
    if (m == 0 || m > n) return {};
    vector<int> result;
    for (int i = 0; i <= n-m; i++) {
        int j = 0;
        while (j < m && s[i+j] == p[j]) j++;
        if (j == m) result.push_back(i);
    }
    return result;
}

vector<int> kmp(const string &s, const string &p) {
    int n = (int)s.size(), m = (int)p.size();
    if (m == 0 || m > n) return {};
    vector<int> prefix(m), result;
    for (int i = 1; i < m; i++) {
        int j = prefix[i-1];
        while (j > 0 && p[i] != p[j]) j = prefix[j-1];
        if (p[i] == p[j]) j++;
        prefix[i] = j;
    }
    int j = 0;
    for (int i = 0; i < n; i++) {
        while (j > 0 && s[i] != p[j]) j = prefix[j-1];
        if (s[i] == p[j]) j++;
        if (j == m) {
            result.push_back(i-m+1);
            j = prefix[j-1];
        }
    }
    return result;
}

vector<int> goodSuffix(const string &p) {
    int m = (int)p.size();
    vector<int> shift(m+1), border(m+1);
    int i = m, j = m+1;
    border[m] = j;
    while (i > 0) {
        while (j <= m && p[i-1] != p[j-1]) {
            if (shift[j] == 0) shift[j] = j-i;
            j = border[j];
        }
        i--;
        j--;
        border[i] = j;
    }
    j = border[0];
    for (i = 0; i <= m; i++) {
        if (shift[i] == 0) shift[i] = j;
        if (i == j) j = border[j];
    }
    return shift;
}

vector<int> boyerMoore(const string &s, const string &p) {
    int n = (int)s.size(), m = (int)p.size();
    if (m == 0 || m > n) return {};
    vector<int> result, shift = goodSuffix(p);
    int last[256];
    for (int &x : last) x = -1;
    for (int i = 0; i < m; i++) last[(unsigned char)p[i]] = i;
    int start = 0;
    while (start <= n-m) {
        int j = m-1;
        while (j >= 0 && p[j] == s[start+j]) j--;
        if (j < 0) {
            result.push_back(start);
            start += shift[0];
        } else {
            int bad = j - last[(unsigned char)s[start+j]];
            if (bad > shift[j+1]) start += bad;
            else start += shift[j+1];
        }
    }
    return result;
}

bool testSearch() {
    struct Test {
        string text, pattern;
        vector<int> expected;
    };
    Test tests[] = {
        {"", "", {}},
        {"", "a", {}},
        {"abc", "", {}},
        {"abc", "abcd", {}},
        {"abc", "x", {}},
        {"abaca", "a", {0, 2, 4}},
        {"abc", "abc", {0}},
        {"abcabc", "abc", {0, 3}},
        {"aaaa", "aa", {0, 1, 2}},
        {"ababa", "aba", {0, 2}},
        {"aaaaaa", "aaab", {}},
        {"abababac", "ababac", {2}}
    };
    for (const Test &test : tests) {
        vector<int> a = naive(test.text, test.pattern);
        vector<int> b = kmp(test.text, test.pattern);
        vector<int> c = boyerMoore(test.text, test.pattern);
        if (a != b || a != c || a != test.expected) return false;
    }
    return true;
}

void printPositions(const string &s, const vector<int> &positions) {
    if (positions.size() == 0) cout << "нет совпадений";
    int i = 0, number = 1;
    for (int x : positions) {
        while (i < x) {
            if (isEllipsis(s, i)) i += 3;
            else i++;
            number++;
        }
        cout << number << ' ';
    }
    cout << '\n';
}

void showSearch(const string &s, const string &p) {
    vector<int> a = naive(s, p);
    vector<int> b = kmp(s, p);
    vector<int> c = boyerMoore(s, p);

    cout << "\n5. Позиции с единицы в исходной строке (регистр учитывается)\n";
    cout << "Линейный  ";
    printPositions(s, a);
    cout << "КМП  ";
    printPositions(s, b);
    cout << "Бойер — Мур  ";
    printPositions(s, c);

    if (a == b && b == c) cout << "Результаты совпадают.\n";
    else cout << "Ошибка! Результаты различаются.\n";
}

struct SearchStats {
    int runs = 0;
    long long total = 0, shortest = 0, longest = 0;
    double average = 0;
};

struct SearchCase {
    string text, pattern;
    vector<int> positions;
    bool repeatedText = false;
    SearchStats stats[3];
};

bool measurePass(vector<SearchCase> &tests, int column,
                 vector<int> search(const string &, const string &)) {
    for (SearchCase &test : tests) {
        vector<int> result = search(test.text, test.pattern);
        if (result != test.positions) return false;

        SearchStats stats;
        const long long targetNs = duration_cast<nanoseconds>(milliseconds(10)).count();
        while (stats.total < targetNs || stats.runs < 30) {
            auto start = steady_clock::now();
            result = search(test.text, test.pattern);
            auto finish = steady_clock::now();
            long long ns = duration_cast<nanoseconds>(finish - start).count();
            if (result != test.positions) return false;
            if (stats.runs == 0 || ns < stats.shortest) stats.shortest = ns;
            if (ns > stats.longest) stats.longest = ns;
            stats.total += ns;
            stats.runs++;
        }
        stats.average = (double)stats.total / stats.runs;
        test.stats[column] = stats;
    }
    return true;
}

void benchmark() {
    vector<SearchCase> tests;
    string block = "abcde1234 ";
    for (int n : {100, 1000, 10000, 100000}) {
        string text;
        for (int i = 0; i < n / 10; i++) text += block;
        for (int m : {2, 5, 10, 20}) {
            if (n == 100000 && m != 20) continue;
            if (m == 20 && n != 1000 && n != 100000) continue;
            SearchCase test;
            test.text = text;
            for (int i = 0; i < m; i++) test.pattern += text[i];
            for (int i = 0; i + m <= n; i += 10) test.positions.push_back(i);
            tests.push_back(test);
        }
    }

    for (int m : {4, 20}) {
        SearchCase test;
        test.text = string(100000, 'a');
        test.repeatedText = true;
        test.pattern = string(m - 1, 'a') + 'b';
        tests.push_back(test);
    }

    if (!measurePass(tests, 0, naive) ||
        !measurePass(tests, 1, kmp) ||
        !measurePass(tests, 2, boyerMoore)) {
        cout << "Ошибка сравнения\n";
        return;
    }

    cout << "\nВремя поиска в нс. Для каждой серии минимум 10 мс и 30 запусков.\n";
    cout << "Для тестов со звёздочкой текст состоит из букв a, образец заканчивается на b.\n";
    cout << "  Длина Образец Найдено Алгоритм    Запуски     Минимум     Среднее    Максимум\n";
    string names[] = {"Линейный ", "КМП      ", "Бойер-Мур"};
    cout << fixed << setprecision(1);
    for (const SearchCase &test : tests) {
        for (int i = 0; i < 3; i++) {
            const SearchStats &stats = test.stats[i];
            cout << (test.repeatedText ? '*' : ' ');
            cout << setw(6) << test.text.size() << setw(8) << test.pattern.size();
            cout << setw(8) << test.positions.size() << ' ' << names[i];
            cout << setw(10) << stats.runs << setw(12) << stats.shortest;
            cout << setw(12) << stats.average << setw(12) << stats.longest << '\n';
        }
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    if (!testParse()) {
        cerr << "Ошибка проверки знаков препинания.\n";
        return 1;
    }
    if (!testSearch()) {
        cerr << "Ошибка проверки алгоритмов поиска.\n";
        return 1;
    }
    string s, edited, mode, path;
    vector<string> words;
    cout << "Обработка строк и последовательностей\n";
    while (true) {
        cout << "1 — с клавиатуры, 2 — из файла\nВаш выбор > ";
        if (!getline(cin, mode)) return 0;
        if (mode.size() != 1) continue;
        if (mode[0] == '1') {
            cout << "Введите от 1 до 50 слов с точкой или многоточием в конце > ";
            if (!getline(cin, s)) return 0;
        } else if (mode[0] == '2') {
            cout << "Имя файла (Enter для input.txt) > ";
            if (!getline(cin, path)) return 0;
            if (!path.size()) path = "input.txt";
            ifstream file(filesystem::u8path(path));
            if (!file) {
                cout << "Не удалось открыть файл.\n";
                continue;
            }
            s = "";
            string line;
            while (getline(file, line)) {
                if (s.size()) s += ' ';
                s += line;
            }
            if (s.size() >= 3 && (unsigned char)s[0] == 239 &&
                (unsigned char)s[1] == 187 && (unsigned char)s[2] == 191) {
                string clean;
                for (size_t i = 3; i < s.size(); i++) clean += s[i];
                s = clean;
            }
        } else continue;
        words.clear();
        edited = "";
        if (parse(s, words, edited)) break;
        cout << "Ошибка ввода. Нужно 1–50 слов по 1–10 латинских букв или цифр и точка или многоточие в конце.\n";
    }
    cout << "\n1. Исходная строка\n" << s << "\n2. После редактирования\n" << edited << '\n';
    int n = (int)words.size();
    cout << "\n3.1. Обратный порядок\n";
    for (int i = n-1; i >= 0; i--) cout << words[i] << ' ';
    vector<string> sorted = sortWords(words);
    cout << "\n3.2. По алфавиту\n";
    for (string w : sorted) cout << w << ' ';
    printGroups(words);
    string chars, p;
    cout << "\nКакие буквы и цифры удалить без учёта регистра? > ";
    if (!getline(cin, chars)) return 0;
    cout << "\n4.1. Первая буква заглавная\n";
    for (string w : words) cout << capitalize(w, false) << ' ';
    cout << "\n4.2. Длины слов\n";
    for (string w : words) cout << w << " (" << w.size() << ") ";
    cout << "\n4.3. После удаления символов\n";
    vector<string> cleaned = removeChars(words, chars);
    for (const string &w : cleaned) {
        if (w.empty()) cout << "[пусто] ";
        else cout << w << ' ';
    }
    printTransformations(words);
    do {
        cout << "\nВведите непустую подстроку для поиска в исходной строке > ";
        if (!getline(cin, p)) return 0;
    } while (!p.size());
    showSearch(s, p);
    benchmark();
    uniqueWords(words);
    cout << "\nНажмите Enter для выхода.";
    getline(cin, mode);
    return 0;
}

