#include <iostream>
#include <vector>
#include <queue>
#include <memory>
#include <cstdint>
#include <cmath>
#include <fstream>
#include <iterator>
#include <string>

struct HuffmanNode {
    uint8_t character; uint64_t frequency;
    std::shared_ptr<HuffmanNode> left, right;
    HuffmanNode(uint8_t ch, uint64_t f) : character(ch), frequency(f), left(nullptr), right(nullptr) {}
    HuffmanNode(std::shared_ptr<HuffmanNode> l, std::shared_ptr<HuffmanNode> r)
        : character(0), frequency(l->frequency + r->frequency), left(l), right(r) {}
};
using Node = std::shared_ptr<HuffmanNode>;

struct NodeComparator {
    bool operator()(const Node& a, const Node& b) const { return a->frequency > b->frequency; }
};

Node build_huffman_tree(const std::vector<uint64_t>& fr) {
    std::priority_queue<Node, std::vector<Node>, NodeComparator> pq;
    for (int i = 0; i < 256; ++i) if (fr[i] > 0) pq.push(std::make_shared<HuffmanNode>((uint8_t)i, fr[i]));
    if (pq.empty()) return nullptr;
    // CORRECCION: el código base hacía make_shared<HuffmanNode>(single, nullptr) -> desreferencia nula.
    // Se añade una hoja ficticia de frecuencia 0 para que el árbol tenga 2 hojas.
    if (pq.size() == 1) pq.push(std::make_shared<HuffmanNode>((uint8_t)(pq.top()->character + 1), 0));
    while (pq.size() > 1) {
        auto l = pq.top(); pq.pop();
        auto r = pq.top(); pq.pop();
        pq.push(std::make_shared<HuffmanNode>(l, r));
    }
    return pq.top();
}

class BitWriter {
    std::vector<uint8_t> buf; uint8_t cur = 0; int n = 0;
public:
    void put_bit(int b) { cur = (uint8_t)((cur << 1) | (b & 1)); if (++n == 8) { buf.push_back(cur); cur = 0; n = 0; } }
    void put_byte(uint8_t v) { for (int i = 7; i >= 0; --i) put_bit((v >> i) & 1); }
    void flush() { if (n) { cur = (uint8_t)(cur << (8 - n)); buf.push_back(cur); cur = 0; n = 0; } }
    std::vector<uint8_t>& data() { return buf; }
};

class BitReader {
    const std::vector<uint8_t>& b; uint64_t pos = 0;
public:
    BitReader(const std::vector<uint8_t>& v) : b(v) {}
    bool has_bits() const { return pos < b.size() * 8; }
    int get_bit() { int r = (b[pos >> 3] >> (7 - (pos & 7))) & 1; ++pos; return r; }
    uint8_t get_byte() { uint8_t v = 0; for (int i = 0; i < 8; ++i) v = (uint8_t)((v << 1) | get_bit()); return v; }
};

void gen_codes(const Node& n, std::vector<uint8_t>& path, std::vector<std::vector<uint8_t>>& codes) {
    if (!n->left && !n->right) { codes[n->character] = path; return; }
    path.push_back(0); gen_codes(n->left, path, codes);
    path.back() = 1;   gen_codes(n->right, path, codes);
    path.pop_back();
}

void write_tree(const Node& n, BitWriter& w) {
    if (!n->left && !n->right) { w.put_bit(1); w.put_byte(n->character); }
    else { w.put_bit(0); write_tree(n->left, w); write_tree(n->right, w); }
}

Node read_tree(BitReader& r) {
    if (r.get_bit()) return std::make_shared<HuffmanNode>(r.get_byte(), 0);
    Node l = read_tree(r); Node rr = read_tree(r);
    return std::make_shared<HuffmanNode>(l, rr);
}

// Formato: [n:64 bits][árbol preorden][payload][padding]
std::vector<uint8_t> compress(const std::vector<uint8_t>& in) {
    BitWriter w; uint64_t n = in.size();
    for (int i = 7; i >= 0; --i) w.put_byte((uint8_t)(n >> (8 * i)));
    if (n) {
        std::vector<uint64_t> fr(256, 0); for (auto c : in) fr[c]++;
        Node root = build_huffman_tree(fr);
        std::vector<std::vector<uint8_t>> codes(256); std::vector<uint8_t> path;
        gen_codes(root, path, codes);
        write_tree(root, w);
        for (auto c : in) for (auto b : codes[c]) w.put_bit(b);
    }
    w.flush(); return w.data();
}

// use_count=false reproduce el decodificador ingenuo (bug del padding)
std::vector<uint8_t> decompress(const std::vector<uint8_t>& comp, bool use_count = true) {
    BitReader r(comp); uint64_t n = 0;
    for (int i = 0; i < 8; ++i) n = (n << 8) | r.get_byte();
    std::vector<uint8_t> out; if (n == 0) return out;
    Node root = read_tree(r);
    while (use_count ? out.size() < n : r.has_bits()) {
        Node p = root;
        while (p->left || p->right) {
            if (!r.has_bits()) return out; // bits incompletos al final: descartar
            p = r.get_bit() ? p->right : p->left;
        }
        out.push_back(p->character);
    }
    return out;
}

double entropy(const std::vector<uint8_t>& in) {
    std::vector<uint64_t> f(256, 0); for (auto c : in) f[c]++;
    double h = 0, n = (double)in.size();
    for (auto x : f) if (x) h -= (x / n) * std::log2(x / n);
    return h;
}

void report(const std::string& name, const std::vector<uint8_t>& in) {
    auto c = compress(in); auto d = decompress(c);
    std::cout << name << ": orig=" << in.size() << " comp=" << c.size()
              << " ratio=" << (in.empty() ? 0.0 : 100.0 * c.size() / in.size()) << "% H=" << entropy(in)
              << " ok=" << (d == in) << "\n";
}

int main(int argc, char** argv) {
    std::string s = "ABRACADABRA_ALGORITMO_AVANZADO_ESCOM";
    std::vector<uint8_t> m(s.begin(), s.end());
    auto c = compress(m);
    auto bad = decompress(c, false), good = decompress(c, true);
    std::cout << "naive : " << std::string(bad.begin(), bad.end()) << "\n";
    std::cout << "fixed : " << std::string(good.begin(), good.end()) << "\n";
    report("mensaje", m);
    for (int i = 1; i < argc; ++i) {
        std::ifstream f(argv[i], std::ios::binary);
        std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), {});
        report(argv[i], d);
    }
    report("A x 1e6", std::vector<uint8_t>(1000000, 'A'));
    report("vacio", {});
    std::vector<uint8_t> rnd(1000000); uint64_t x = 88172645463325252ULL;
    for (auto& b : rnd) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; b = (uint8_t)(x >> 24); }
    report("aleatorio 1MB", rnd);
    return 0;
}
