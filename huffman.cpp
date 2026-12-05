#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <queue>
#include <memory>
#include <string>
#include <cstdint>
#include <cmath>
#include <iomanip>
#include <chrono>
#include <algorithm>
using namespace std;
using Reloj = chrono::steady_clock;

struct HuffmanNode {
    uint8_t character;
    uint64_t frequency;
    uint64_t order;
    shared_ptr<HuffmanNode> left;
    shared_ptr<HuffmanNode> right;
    HuffmanNode(uint8_t ch, uint64_t freq, uint64_t ord)
        : character(ch), frequency(freq), order(ord), left(nullptr), right(nullptr) {}
    HuffmanNode(shared_ptr<HuffmanNode> l, shared_ptr<HuffmanNode> r, uint64_t ord)
        : character(0), frequency(l->frequency + r->frequency), order(ord), left(l), right(r) {}
    bool isLeaf() const { return !left && !right; }
};
using NodePtr = shared_ptr<HuffmanNode>;

struct NodeComparator {
    bool operator()(const NodePtr& a, const NodePtr& b) const {
        if (a->frequency != b->frequency) return a->frequency > b->frequency;
        return a->order > b->order;
    }
};

NodePtr build_huffman_tree(const vector<uint64_t>& frequencies) {
    priority_queue<NodePtr, vector<NodePtr>, NodeComparator> min_heap;
    uint64_t order = 0;
    for (int i = 0; i < 256; ++i) {
        if (frequencies[i] > 0) {
            min_heap.push(make_shared<HuffmanNode>(static_cast<uint8_t>(i), frequencies[i], order++));
        }
    }
    if (min_heap.empty()) return nullptr;
    while (min_heap.size() > 1) {
        auto left = min_heap.top(); min_heap.pop();
        auto right = min_heap.top(); min_heap.pop();
        min_heap.push(make_shared<HuffmanNode>(left, right, order++));
    }
    return min_heap.top();
}

class BitWriter {
public:
    void writeBit(unsigned bit) {
        current = static_cast<uint8_t>((current << 1) | (bit & 1u));
        if (++count == 8) {
            buffer.push_back(current);
            current = 0;
            count = 0;
        }
    }
    void writeBits(uint64_t value, int n) {
        for (int i = n - 1; i >= 0; --i) writeBit(static_cast<unsigned>((value >> i) & 1u));
    }
    void flush() {
        if (count > 0) {
            current = static_cast<uint8_t>(current << (8 - count));
            buffer.push_back(current);
            current = 0;
            count = 0;
        }
    }
    uint64_t bitCount() const { return buffer.size() * 8 + count; }
    const vector<uint8_t>& bytes() const { return buffer; }
private:
    vector<uint8_t> buffer;
    uint8_t current = 0;
    int count = 0;
};

class BitReader {
public:
    BitReader(const vector<uint8_t>& data, size_t startByte = 0)
        : data(data), position(startByte * 8) {}
    unsigned readBit() {
        size_t byteIndex = position >> 3;
        if (byteIndex >= data.size()) { position++; return 0; }
        unsigned bit = (data[byteIndex] >> (7 - (position & 7))) & 1u;
        position++;
        return bit;
    }
    uint64_t readBits(int n) {
        uint64_t value = 0;
        for (int i = 0; i < n; ++i) value = (value << 1) | readBit();
        return value;
    }
    bool exhausted() const { return (position >> 3) >= data.size(); }
    size_t bitPosition() const { return position; }
private:
    const vector<uint8_t>& data;
    size_t position;
};

void build_codes(const NodePtr& node, vector<uint8_t>& path, vector<vector<uint8_t>>& codes) {
    if (!node) return;
    if (node->isLeaf()) {
        codes[node->character] = path;
        return;
    }
    path.push_back(0);
    build_codes(node->left, path, codes);
    path.back() = 1;
    build_codes(node->right, path, codes);
    path.pop_back();
}

void write_tree(const NodePtr& node, BitWriter& writer) {
    if (node->isLeaf()) {
        writer.writeBit(1);
        writer.writeBits(node->character, 8);
        return;
    }
    writer.writeBit(0);
    write_tree(node->left, writer);
    write_tree(node->right, writer);
}

NodePtr read_tree(BitReader& reader) {
    if (reader.readBit() == 1) {
        auto leaf = make_shared<HuffmanNode>(static_cast<uint8_t>(reader.readBits(8)), 0, 0);
        return leaf;
    }
    auto left = read_tree(reader);
    auto right = read_tree(reader);
    return make_shared<HuffmanNode>(left, right, 0);
}

vector<uint8_t> read_file(const string& path) {
    ifstream in(path, ios::binary);
    if (!in) throw runtime_error("no se pudo abrir " + path);
    return vector<uint8_t>((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
}

void write_file(const string& path, const vector<uint8_t>& data) {
    ofstream out(path, ios::binary);
    out.write(reinterpret_cast<const char*>(data.data()), data.size());
}

vector<uint8_t> compress(const vector<uint8_t>& input) {
    vector<uint64_t> freq(256, 0);
    for (uint8_t b : input) freq[b]++;
    BitWriter writer;
    writer.writeBits(input.size(), 64);
    if (input.empty()) {
        writer.flush();
        return writer.bytes();
    }
    auto root = build_huffman_tree(freq);
    write_tree(root, writer);
    if (!root->isLeaf()) {
        vector<vector<uint8_t>> codes(256);
        vector<uint8_t> path;
        build_codes(root, path, codes);
        for (uint8_t b : input) {
            for (uint8_t bit : codes[b]) writer.writeBit(bit);
        }
    }
    writer.flush();
    return writer.bytes();
}

vector<uint8_t> decompress(const vector<uint8_t>& packed) {
    BitReader reader(packed);
    uint64_t total = reader.readBits(64);
    vector<uint8_t> output;
    if (total == 0) return output;
    output.reserve(total);
    auto root = read_tree(reader);
    if (root->isLeaf()) {
        output.assign(total, root->character);
        return output;
    }
    for (uint64_t i = 0; i < total; ++i) {
        const HuffmanNode* node = root.get();
        while (!node->isLeaf()) node = reader.readBit() ? node->right.get() : node->left.get();
        output.push_back(node->character);
    }
    return output;
}

double entropy_of(const vector<uint64_t>& freq, uint64_t n) {
    double h = 0;
    for (uint64_t f : freq) {
        if (f > 0) {
            double p = static_cast<double>(f) / n;
            h -= p * log2(p);
        }
    }
    return h;
}

void show_stats(const string& message) {
    vector<uint64_t> freq(256, 0);
    for (unsigned char c : message) freq[c]++;
    uint64_t n = message.size();
    auto root = build_huffman_tree(freq);
    vector<vector<uint8_t>> codes(256);
    vector<uint8_t> path;
    build_codes(root, path, codes);
    vector<int> symbols;
    for (int i = 0; i < 256; ++i) if (freq[i] > 0) symbols.push_back(i);
    sort(symbols.begin(), symbols.end(), [&](int a, int b) {
        if (freq[a] != freq[b]) return freq[a] > freq[b];
        return a < b;
    });
    double h = entropy_of(freq, n), average = 0;
    uint64_t totalBits = 0;
    cout << fixed << setprecision(4);
    for (int s : symbols) {
        string code;
        for (uint8_t b : codes[s]) code += char('0' + b);
        double p = static_cast<double>(freq[s]) / n;
        cout << "'" << char(s) << "' f=" << freq[s] << " p=" << p << " codigo=" << code
             << " longitud=" << code.size() << "\n";
        average += p * code.size();
        totalBits += freq[s] * code.size();
    }
    size_t k = symbols.size();
    cout << "N=" << n << " k=" << k << "\n";
    cout << "H(X)=" << h << " bits/simbolo\n";
    cout << "L=" << average << " bits/simbolo\n";
    cout << "Bits totales=" << totalBits << " bytes=" << (totalBits + 7) / 8 << "\n";
    cout << "H <= L < H+1: " << ((h <= average + 1e-12 && average < h + 1) ? "si" : "no") << "\n";
    cout << "Opcion A: " << 256 * 4 << " bytes\n";
    uint64_t bitsB = (2 * k - 1) + 8 * k;
    cout << "Opcion B: " << bitsB << " bits = " << (bitsB + 7) / 8 << " bytes\n";
}

void padding_demo(const string& message) {
    vector<uint64_t> freq(256, 0);
    for (unsigned char c : message) freq[c]++;
    auto root = build_huffman_tree(freq);
    vector<vector<uint8_t>> codes(256);
    vector<uint8_t> path;
    build_codes(root, path, codes);
    BitWriter writer;
    for (unsigned char c : message) for (uint8_t bit : codes[c]) writer.writeBit(bit);
    uint64_t validBits = writer.bitCount();
    writer.flush();
    const auto& data = writer.bytes();
    cout << "Bits validos: " << validBits << " bytes: " << data.size()
         << " relleno: " << data.size() * 8 - validBits << "\n";

    BitReader reader(data);
    string sinCabecera;
    while (reader.bitPosition() < data.size() * 8) {
        const HuffmanNode* node = root.get();
        while (!node->isLeaf()) node = reader.readBit() ? node->right.get() : node->left.get();
        sinCabecera += char(node->character);
    }
    cout << "Sin cabecera:  " << sinCabecera << " (" << sinCabecera.size() << " caracteres)\n";

    BitReader reader2(data);
    string conTotal;
    for (size_t i = 0; i < message.size(); ++i) {
        const HuffmanNode* node = root.get();
        while (!node->isLeaf()) node = reader2.readBit() ? node->right.get() : node->left.get();
        conTotal += char(node->character);
    }
    cout << "Con total N:   " << conTotal << " (" << conTotal.size() << " caracteres)\n";

    BitReader reader3(data);
    string conValidos;
    while (reader3.bitPosition() < validBits) {
        const HuffmanNode* node = root.get();
        while (!node->isLeaf()) node = reader3.readBit() ? node->right.get() : node->left.get();
        conValidos += char(node->character);
    }
    cout << "Con bits validos: " << conValidos << " (" << conValidos.size() << " caracteres)\n";
}

double elapsed(Reloj::time_point t0) {
    return chrono::duration<double, milli>(Reloj::now() - t0).count();
}

void naive_demo(const string& inPath, const string& outPath, bool quadratic) {
    auto input = read_file(inPath);
    vector<uint64_t> freq(256, 0);
    for (uint8_t b : input) freq[b]++;
    auto root = build_huffman_tree(freq);
    vector<vector<uint8_t>> codes(256);
    vector<uint8_t> path;
    build_codes(root, path, codes);
    vector<string> textCodes(256);
    for (int i = 0; i < 256; ++i) for (uint8_t b : codes[i]) textCodes[i] += char('0' + b);
    if (root && root->isLeaf()) textCodes[root->character] = "0";
    auto t0 = Reloj::now();
    string big;
    for (uint8_t b : input) {
        if (quadratic) big = big + textCodes[b];
        else big += textCodes[b];
    }
    ofstream out(outPath, ios::binary);
    out << big;
    out.close();
    cout << "Original: " << input.size() << " bytes\n";
    cout << "Cadena de texto: " << big.size() << " bytes ("
         << fixed << setprecision(2) << 100.0 * big.size() / max<size_t>(1, input.size()) << "% del original)\n";
    cout << "Tamano si se empaquetara: " << (big.size() + 7) / 8 << " bytes\n";
    cout << "Tiempo: " << elapsed(t0) << " ms\n";
}

int main(int argc, char** argv) {
    if (argc < 3) {
        cerr << "uso: huffman c|d entrada salida\n"
             << "     huffman m \"mensaje\"\n"
             << "     huffman p \"mensaje\"\n"
             << "     huffman i entrada salida [cuadratico]\n";
        return 1;
    }
    string mode = argv[1];
    try {
        if (mode == "m") {
            show_stats(argv[2]);
        } else if (mode == "p") {
            padding_demo(argv[2]);
        } else if (mode == "i" && argc >= 4) {
            naive_demo(argv[2], argv[3], argc >= 5);
        } else if ((mode == "c" || mode == "d") && argc >= 4) {
            auto input = read_file(argv[2]);
            auto t0 = Reloj::now();
            auto result = (mode == "c") ? compress(input) : decompress(input);
            double ms = elapsed(t0);
            write_file(argv[3], result);
            cout << (mode == "c" ? "Original: " : "Comprimido: ") << input.size() << " bytes\n";
            cout << (mode == "c" ? "Comprimido: " : "Descomprimido: ") << result.size() << " bytes\n";
            if (mode == "c") {
                cout << fixed << setprecision(2) << "Ratio: "
                     << (input.empty() ? 0.0 : 100.0 * result.size() / input.size()) << "%\n";
            }
            cout << "Tiempo: " << ms << " ms\n";
        } else {
            cerr << "argumentos invalidos\n";
            return 1;
        }
    } catch (const exception& e) {
        cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
