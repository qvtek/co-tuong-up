// Cờ tướng úp engine. A port of the JavaScript engine in index.html (same board encoding, same
// evaluation, same search), with lazy SMP: every thread searches the same root and they share
// the transposition table, so more cores give a deeper search.
#include "ctu_engine.h"
#include "json.h"

#include <algorithm>
#include <array>
#include <functional>
#include <string>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

namespace ctu {
namespace {

enum { K = 1, A = 2, E = 3, H = 4, R = 5, C = 6, P = 7, UNK = 9 };
constexpr int MATE = 100000, INF = 1000000000;
const int BV[8] = {0, 0, 22, 24, 40, 90, 45, 10};

// ---------- tables built once ----------
int ROW[90], COL[90];
int8_t MT[32];
// Small fixed-size square list: no heap indirection in the move generator.
struct SL {
  uint8_t n = 0, v[18];
  void push_back(int x) { v[n++] = (uint8_t)x; }
  size_t size() const { return n; }
  int operator[](size_t i) const { return v[i]; }
  const uint8_t* begin() const { return v; }
  const uint8_t* end() const { return v + n; }
};
SL KM[2][90], ADA[90], ADP[2][90], ELA[90], ELO[2][90], HO[90], HA[90], RAY[90 * 4];
int PF[2][90];
SL PSD[2][90], PAT[2][90];
uint64_t Z[32 * 90], ZS;
int8_t LMR[64][64];

bool on(int r, int c) { return r >= 0 && r < 10 && c >= 0 && c < 9; }
bool inPal(int s, int r, int c) { return c >= 3 && c <= 5 && (s == 0 ? r >= 7 : r <= 2); }
bool ownSide(int s, int r) { return s == 0 ? r >= 5 : r <= 4; }
bool crossed(int s, int r) { return s == 0 ? r <= 4 : r >= 5; }

void buildTables() {
  static std::once_flag once;
  std::call_once(once, [] {
    for (int i = 0; i < 90; i++) { ROW[i] = i / 9; COL[i] = i % 9; }
    for (int p = 0; p < 32; p++) { int k = p & 15; MT[p] = k <= 7 ? k : (k >= 10 ? k - 8 : 0); }
    const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    const int DG[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    const int HM[8][2] = {{-2, -1}, {-2, 1}, {2, -1}, {2, 1}, {-1, -2}, {1, -2}, {-1, 2}, {1, 2}};
    for (int i = 0; i < 90; i++) {
      int r = ROW[i], c = COL[i];
      for (int s = 0; s < 2; s++) {
        for (auto& d : D4) if (on(r + d[0], c + d[1]) && inPal(s, r + d[0], c + d[1])) KM[s][i].push_back((r + d[0]) * 9 + c + d[1]);
        for (auto& d : DG) if (on(r + d[0], c + d[1]) && inPal(s, r + d[0], c + d[1])) ADP[s][i].push_back((r + d[0]) * 9 + c + d[1]);
        for (auto& d : DG) { int tr = r + 2 * d[0], tc = c + 2 * d[1];
          if (on(tr, tc) && ownSide(s, tr)) { ELO[s][i].push_back(tr * 9 + tc); ELO[s][i].push_back((r + d[0]) * 9 + c + d[1]); } }
        int f = s == 0 ? -1 : 1;
        PF[s][i] = on(r + f, c) ? (r + f) * 9 + c : -1;
        if (crossed(s, r)) { if (c > 0) PSD[s][i].push_back(i - 1); if (c < 8) PSD[s][i].push_back(i + 1); }
        if (on(r - f, c)) PAT[s][i].push_back((r - f) * 9 + c);
        if (crossed(s, r)) { if (c > 0) PAT[s][i].push_back(i - 1); if (c < 8) PAT[s][i].push_back(i + 1); }
      }
      for (auto& d : DG) if (on(r + d[0], c + d[1])) ADA[i].push_back((r + d[0]) * 9 + c + d[1]);
      for (auto& d : DG) { int tr = r + 2 * d[0], tc = c + 2 * d[1];
        if (on(tr, tc)) { ELA[i].push_back(tr * 9 + tc); ELA[i].push_back((r + d[0]) * 9 + c + d[1]); } }
      for (auto& d : HM) {
        int a = d[0], b = d[1], tr = r + a, tc = c + b;
        bool vert = a == 2 || a == -2;
        if (on(tr, tc)) { HO[i].push_back(tr * 9 + tc); HO[i].push_back(vert ? (r + a / 2) * 9 + c : r * 9 + c + b / 2); }
        int sr = r - a, sc = c - b;  // a horse there jumping by (a,b) lands on i
        if (on(sr, sc)) { HA[i].push_back(sr * 9 + sc); HA[i].push_back(vert ? (sr + a / 2) * 9 + sc : sr * 9 + sc + b / 2); }
      }
      for (int d = 0; d < 4; d++) { int tr = r + D4[d][0], tc = c + D4[d][1];
        while (on(tr, tc)) { RAY[i * 4 + d].push_back(tr * 9 + tc); tr += D4[d][0]; tc += D4[d][1]; } }
    }
    std::mt19937_64 rng(0x5eed1234abcdULL);
    for (auto& z : Z) z = rng();
    ZS = rng();
    for (int d = 0; d < 64; d++) for (int n = 0; n < 64; n++)
      LMR[d][n] = (d < 3 || n < 1) ? 0 : (int8_t)std::max(0.0, std::floor(0.6 + std::log((double)d) * std::log((double)n) / 2.4));
  });
}

int pst(int k, int s, int i, bool eg) {
  int r = ROW[i], c = COL[i], adv = s == 0 ? 9 - r : r, cd = c > 4 ? c - 4 : 4 - c;
  switch (k) {
    case K: return -4 * adv - (c != 4 ? 1 : 0);
    case A: return 22;
    case E: return 24;
    case H: { int v = eg ? 46 : 40; if (adv >= 5) { v += 6; if (adv >= 6 && adv <= 8 && cd <= 2) v += 8; } if (cd == 4) v -= 6; if (adv == 0) v -= 4; return v; }
    case R: { int v = 90; if (adv >= 5) v += 6; if (adv == 8) v += 3; if (adv <= 1 && cd >= 3) v -= 4; if (cd == 4 && adv <= 4) v -= 2; return v; }
    case C: { int v = eg ? 39 : 45; if (c == 4 && adv <= 3) v += 5; if (adv == 9) v += 4; if (adv >= 6 && cd <= 1) v += 3; return v; }
    case P: { if (adv <= 4) return 10 + (c == 4 ? 2 : 0); int v = eg ? 26 : 20; if (adv >= 6 && adv <= 8 && cd <= 2) v += 10; else if (adv >= 6) v += 4; if (adv == 9) v -= 12; return v; }
  }
  return 0;
}

// ---------- shared transposition table (lockless: key stored xor data) ----------
struct TTEntry { std::atomic<uint64_t> key{0}, data{0}; };
struct TT {
  std::unique_ptr<TTEntry[]> t;
  uint64_t mask = 0;
  void init(int bits) { if (!t || mask != (1ULL << bits) - 1) { t.reset(new TTEntry[1ULL << bits]); mask = (1ULL << bits) - 1; } clear(); }
  void clear() { for (uint64_t i = 0; i <= mask; i++) { t[i].key.store(0, std::memory_order_relaxed); t[i].data.store(0, std::memory_order_relaxed); } }
  // data: score (32, offset) | move (14) | depth (8) | flag (2)
  bool probe(uint64_t h, int& v, int& m, int& d, int& f) const {
    const TTEntry& e = t[h & mask];
    uint64_t dt = e.data.load(std::memory_order_relaxed), k = e.key.load(std::memory_order_relaxed);
    if ((k ^ dt) != h || !dt) return false;
    f = (int)(dt & 3); d = (int)((dt >> 2) & 255); m = (int)((dt >> 10) & 16383); v = (int)(int32_t)(uint32_t)(dt >> 32);
    return f != 0;
  }
  void store(uint64_t h, int v, int m, int d, int f) {
    uint64_t dt = ((uint64_t)(uint32_t)v << 32) | ((uint64_t)(m & 16383) << 10) | ((uint64_t)(d & 255) << 2) | (uint64_t)f;
    TTEntry& e = t[h & mask];
    e.data.store(dt, std::memory_order_relaxed); e.key.store(h ^ dt, std::memory_order_relaxed);
  }
};

struct Stop {};

struct Shared {
  TT tt;
  std::atomic<bool> stop{false};
  std::atomic<bool>* ext = nullptr;
  std::chrono::steady_clock::time_point deadline;
  bool timeUp() const {
    return stop.load(std::memory_order_relaxed) || (ext && ext->load(std::memory_order_relaxed)) ||
           std::chrono::steady_clock::now() > deadline;
  }
};

struct RootMove { int m; double v = 0, n = 0; double tv[8]; bool has[8] = {}; int ty = 0; };

struct Req {
  int id = 0, board[90] = {}, side = 0, ply = 0, pool[2][8] = {}, multi = 3, time = 1000, maxDepth = 60, vary = 0, varyPly = 0, threads = 0;
  double hv[2] = {30, 30}, noise = 0;
  bool choose = false, analyze = false;
  std::vector<std::array<int, 90>> histB;
  std::vector<int> histChk;
};

// ---------- one searching thread ----------
struct Searcher {
  Shared* sh;
  const Req* rq;
  int8_t B[90];
  int kpos[2];
  uint64_t h = 0;
  int MG = 0, EG = 0, NK = 0, CNT[32];
  int PMG[32 * 90], PEG[32 * 90];
  int MV[1 << 15], SC[1 << 15], sp = 0;
  int hist[90 * 128], k1[256], k2[256];
  uint64_t stH[1100]; int8_t stChk[1100]; int stBar[1100]; int BASE = 0;
  long long nodes = 0;
  int RFM = 30, FM = 35, HMARG = 40;

  void setSq(int i, int v) {
    int o = B[i];
    if (o) { h ^= Z[o * 90 + i]; MG -= PMG[o * 90 + i]; EG -= PEG[o * 90 + i]; CNT[o]--; if ((o & 15) != K) NK--; }
    B[i] = (int8_t)v;
    if (v) { h ^= Z[v * 90 + i]; MG += PMG[v * 90 + i]; EG += PEG[v * 90 + i]; CNT[v]++; if ((v & 15) != K) NK++; }
  }
  void buildPST() {
    for (int p = 0; p < 32; p++) { int s = p >> 4, k = p & 15;
      for (int i = 0; i < 90; i++) { int mg = 0, eg = 0;
        if (k >= 1 && k <= 7) { mg = pst(k, s, i, false); eg = pst(k, s, i, true); }
        else if (k >= 9) { mg = eg = (int)std::lround(rq->hv[s]); }
        PMG[p * 90 + i] = s ? -mg : mg; PEG[p * 90 + i] = s ? -eg : eg; } }
  }
  void load() {
    buildPST();
    h = 0; MG = EG = NK = 0; std::memset(CNT, 0, sizeof CNT); std::memset(B, 0, sizeof B); kpos[0] = kpos[1] = -1;
    for (int i = 0; i < 90; i++) { setSq(i, rq->board[i]); int p = rq->board[i]; if (p && (p & 15) == K) kpos[p >> 4] = i; }
    if (rq->side == 1) h ^= ZS;
    std::memset(hist, 0, sizeof hist); std::memset(k1, 0, sizeof k1); std::memset(k2, 0, sizeof k2);
    sp = 0; nodes = 0;
    int n = (int)rq->histB.size(); if (n > 400) n = 400;
    int off = (int)rq->histB.size() - n;
    BASE = n ? n - 1 : 0;
    for (int k = 0; k < BASE; k++) {
      uint64_t hh = 0; const auto& b = rq->histB[off + k];
      for (int i = 0; i < 90; i++) if (b[i]) hh ^= Z[b[i] * 90 + i];
      int sd = ((BASE - k) % 2 == 0) ? rq->side : 1 - rq->side;
      stH[k] = hh ^ (sd == 1 ? ZS : 0); stChk[k] = rq->histChk[off + k] ? 1 : 0; stBar[k] = 0;
    }
    stH[BASE] = h; stChk[BASE] = inCheck(rq->side) ? 1 : 0; stBar[BASE] = 0;
  }

  int gen(int s, bool cap, int o) {
    for (int i = 0; i < 90; i++) {
      int p = B[i]; if (!p || (p >> 4) != s) continue;
      int k = p & 15, t = MT[p]; if (!t) continue; int fi = i << 7;
      auto addList = [&](const SL& L) { for (int sq : L) { int q = B[sq]; if (q ? (q >> 4) != s : !cap) MV[o++] = fi | sq; } };
      auto addPairs = [&](const SL& L) { for (size_t j = 0; j < L.size(); j += 2) { if (B[L[j + 1]]) continue; int q = B[L[j]]; if (q ? (q >> 4) != s : !cap) MV[o++] = fi | L[j]; } };
      switch (t) {
        case K: addList(KM[s][i]); break;
        case A: addList(k == A ? ADA[i] : ADP[s][i]); break;
        case E: addPairs(k == E ? ELA[i] : ELO[s][i]); break;
        case H: addPairs(HO[i]); break;
        case R: for (int d = 0; d < 4; d++) for (int sq : RAY[i * 4 + d]) { int q = B[sq]; if (q) { if ((q >> 4) != s) MV[o++] = fi | sq; break; } if (!cap) MV[o++] = fi | sq; } break;
        case C: for (int d = 0; d < 4; d++) { const auto& L = RAY[i * 4 + d]; size_t j = 0;
            for (; j < L.size(); j++) { if (B[L[j]]) break; if (!cap) MV[o++] = fi | L[j]; }
            for (j++; j < L.size(); j++) { int q = B[L[j]]; if (q) { if ((q >> 4) != s) MV[o++] = fi | L[j]; break; } } } break;
        case P: { int f = PF[s][i]; if (f >= 0) { int q = B[f]; if (q ? (q >> 4) != s : !cap) MV[o++] = fi | f; } addList(PSD[s][i]); break; }
      }
    }
    return o;
  }
  bool attacked(int i, int by) const {
    for (int d = 0; d < 4; d++) { const auto& L = RAY[i * 4 + d]; size_t j = 0;
      for (; j < L.size(); j++) { int q = B[L[j]]; if (q) { if ((q >> 4) == by) { int t = MT[q]; if (t == R || (t == K && d < 2)) return true; } break; } }
      for (j++; j < L.size(); j++) { int q = B[L[j]]; if (q) { if ((q >> 4) == by && MT[q] == C) return true; break; } } }
    { const auto& L = HA[i]; for (size_t j = 0; j < L.size(); j += 2) { int q = B[L[j]]; if (q && (q >> 4) == by && MT[q] == H && !B[L[j + 1]]) return true; } }
    for (int sq : PAT[by][i]) { int q = B[sq]; if (q && (q >> 4) == by && MT[q] == P) return true; }
    for (int sq : ADA[i]) { int q = B[sq]; if (q && (q >> 4) == by && MT[q] == A && ((q & 15) == A || inPal(by, ROW[i], COL[i]))) return true; }
    { const auto& L = ELA[i]; for (size_t j = 0; j < L.size(); j += 2) { int q = B[L[j]]; if (q && (q >> 4) == by && MT[q] == E && !B[L[j + 1]] && ((q & 15) == E || ownSide(by, ROW[i]))) return true; } }
    return false;
  }
  bool inCheck(int s) const { return kpos[s] >= 0 && attacked(kpos[s], 1 - s); }
  int make(int m) {
    int f = m >> 7, t = m & 127, p = B[f], q = B[t];
    setSq(t, (p & 15) >= 10 ? ((p & 16) | UNK) : p); setSq(f, 0); h ^= ZS;
    if ((p & 15) == K) kpos[p >> 4] = t; else if ((q & 15) == K) kpos[q >> 4] = -1;
    return (p << 8) | q;
  }
  void unmake(int m, int u) {
    int f = m >> 7, t = m & 127, p = u >> 8, q = u & 255;
    setSq(f, p); setSq(t, q); h ^= ZS;
    if ((p & 15) == K) kpos[p >> 4] = f; else if ((q & 15) == K) kpos[q >> 4] = t;
  }
  int evaluate(int s) const {
    int ph = NK >= 24 ? 16 : NK <= 8 ? 0 : NK - 8;
    int sc = (MG * ph + EG * (16 - ph)) / 16;
    int kd0 = CNT[A] + CNT[E] + CNT[8 + A] + CNT[8 + E], kd1 = CNT[16 + A] + CNT[16 + E] + CNT[24 + A] + CNT[24 + E];
    sc += (kd0 < 2 ? -(2 - kd0) * 8 : 0) - (kd1 < 2 ? -(2 - kd1) * 8 : 0);
    return (s == 0 ? sc : -sc) + 4;
  }
  static int vicVal(int q) { int k = q & 15; return k >= 9 ? 30 : (k == K ? 1000 : BV[k]); }
  static int attVal(int p) { int k = p & 15; return k >= 9 ? 30 : (k == K ? 5 : BV[k]); }
  void tick() { if ((++nodes & 4095) == 0 && sh->timeUp()) throw Stop(); }
  void pick(int j, int e) {
    int bi = j; for (int x = j + 1; x < e; x++) if (SC[x] > SC[bi]) bi = x;
    if (bi != j) { std::swap(MV[bi], MV[j]); std::swap(SC[bi], SC[j]); }
  }
  int qs(int s, int alpha, int beta, int qd) {
    tick();
    int st = evaluate(s); if (st >= beta) return st; if (st > alpha) alpha = st; if (qd >= 8) return st;
    int a = sp, e = gen(s, true, a); sp = e;
    for (int j = a; j < e; j++) { int m = MV[j]; SC[j] = vicVal(B[m & 127]) * 16 - attVal(B[m >> 7]); }
    for (int j = a; j < e; j++) {
      pick(j, e); int m = MV[j], q = B[m & 127];
      if ((q & 15) == K) { sp = a; return MATE - 1; }
      if (st + vicVal(q) + 20 < alpha) continue;
      int u = make(m); int v = -qs(1 - s, -beta, -alpha, qd + 1); unmake(m, u);
      if (v >= beta) { sp = a; return v; } if (v > alpha) alpha = v;
    }
    sp = a; return alpha;
  }
  bool hasMajor(int s) const { int o = s << 4;
    return CNT[o + R] + CNT[o + H] + CNT[o + C] > 0 || CNT[o + 8 + R] + CNT[o + 8 + H] + CNT[o + 8 + C] + CNT[o + 10] + CNT[o + 11] + CNT[o + 15] >= 3; }
  // A repeated position: whoever gave check on every move of the cycle loses (perpetual check); otherwise a draw.
  bool repScore(int n, int& out) const {
    for (int j = n - 4; j >= stBar[n]; j -= 2) {
      if (stH[j] == stH[n]) {
        bool meAll = true, oppAll = true;
        for (int i = j + 1; i <= n; i++) { if ((n - i) % 2 == 0) { if (!stChk[i]) oppAll = false; } else { if (!stChk[i]) meAll = false; } }
        // perpetual check loses: scored like being mated right here, so a lost side keeps fighting instead
        out = (oppAll && !meAll) ? MATE - (n - BASE) : (meAll && !oppAll) ? -MATE + (n - BASE) : 0;
        return true;
      }
    }
    return false;
  }
  int search(int s, int depth, int alpha, int beta, int ply, bool nullOk) {
    tick();
    bool chk = inCheck(s);
    int sn = BASE + ply; if (sn >= 1090) return evaluate(s);
    stH[sn] = h; stChk[sn] = chk; stBar[sn] = nullOk ? stBar[sn - 1] : sn;
    int rs; if (repScore(sn, rs)) return rs;
    if (chk && ply < 40) depth++;
    if (depth <= 0) return qs(s, alpha, beta, 0);
    bool pvN = beta - alpha > 1;
    int ttMove = 0, tv, tm, td, tf;
    if (sh->tt.probe(h, tv, tm, td, tf)) { ttMove = tm;
      if (td >= depth && !pvN) { if (tv > MATE - 500) tv -= ply; else if (tv < -MATE + 500) tv += ply;
        if (tf == 1) return tv; if (tf == 2 && tv >= beta) return tv; if (tf == 3 && tv <= alpha) return tv; } }
    int ev = chk ? -INF : evaluate(s);
    if (!pvN && !chk && depth <= 3 && beta > -MATE + 500 && beta < MATE - 500 && ev - RFM * depth >= beta) return ev;
    if (!pvN && nullOk && !chk && depth >= 3 && ev >= beta && beta < MATE - 500 && hasMajor(s)) {
      int Rn = depth >= 7 ? 3 : 2;
      h ^= ZS; int v = -search(1 - s, depth - 1 - Rn, -beta, -beta + 1, ply + 1, false); h ^= ZS;
      if (v >= beta) return v > MATE - 500 ? beta : v;
    }
    int a = sp, e = gen(s, false, a); sp = e;
    int kk1 = k1[ply], kk2 = k2[ply];
    for (int j = a; j < e; j++) { int m = MV[j], q = B[m & 127];
      SC[j] = m == ttMove ? 100000000 : q ? 10000000 + vicVal(q) * 16 - attVal(B[m >> 7]) : m == kk1 ? 9000000 : m == kk2 ? 8000000 : hist[m]; }
    int best = -INF, bestM = 0, n = 0, a0 = alpha;
    bool fut = !pvN && !chk && depth <= 2 && alpha > -MATE + 500 && ev + FM * depth <= alpha;
    for (int j = a; j < e; j++) {
      pick(j, e); int m = MV[j];
      int u = make(m); if (inCheck(s)) { unmake(m, u); continue; } n++;
      bool cap = (u & 255) != 0, hid = ((u >> 8) & 15) >= 10, quiet = !cap && !hid && m != kk1 && m != kk2 && m != ttMove;
      bool gives = false;
      if (quiet && !chk && n > 1 && (fut || depth >= 3)) { gives = inCheck(1 - s);
        if (fut && !gives) { unmake(m, u); if (ev + FM * depth > best) best = ev + FM * depth; continue; } }
      int v;
      if (n == 1) v = -search(1 - s, depth - 1, -beta, -alpha, ply + 1, true);
      else {
        int red = 0;
        if (quiet && !chk && !gives && depth >= 3) { red = LMR[depth < 63 ? depth : 63][n < 63 ? n : 63]; if (pvN && red > 0) red--; if (red > depth - 2) red = depth - 2; }
        v = -search(1 - s, depth - 1 - red, -alpha - 1, -alpha, ply + 1, true);
        if (v > alpha && red) v = -search(1 - s, depth - 1, -alpha - 1, -alpha, ply + 1, true);
        if (v > alpha && v < beta && pvN) v = -search(1 - s, depth - 1, -beta, -alpha, ply + 1, true);
      }
      unmake(m, u);
      if (v > best) { best = v; bestM = m; }
      if (v > alpha) alpha = v;
      if (alpha >= beta) {
        if (!cap) { if (kk1 != m) { k2[ply] = kk1; k1[ply] = m; } hist[m] += depth * depth;
          if (hist[m] > 1000000) for (int& x : hist) x >>= 1; }
        break;
      }
    }
    sp = a;
    if (!n) return -MATE + ply;
    int sv = best; if (sv > MATE - 500) sv += ply; else if (sv < -MATE + 500) sv -= ply;
    sh->tt.store(h, sv, bestM, depth, best <= a0 ? 3 : best >= beta ? 2 : 1);
    return best;
  }
  std::vector<int> legalMoves(int s) {
    int e = gen(s, false, sp); std::vector<int> out;
    for (int j = sp; j < e; j++) { int m = MV[j], u = make(m); if (!inCheck(s)) out.push_back(m); unmake(m, u); }
    return out;
  }
  // Principal variation after root move m: follow TT moves, stop after a face-down piece moves.
  std::vector<int> pvOf(int m, int s) {
    std::vector<int> line{m}; std::vector<std::pair<int, int>> und; int side = s, mv = m;
    for (int k = 0; k < 12; k++) {
      bool hidden = (B[mv >> 7] & 15) >= 10; int u = make(mv); und.push_back({mv, u}); side = 1 - side;
      if (hidden || k == 11) break;
      int tv, tm, td, tf; if (!sh->tt.probe(h, tv, tm, td, tf) || !tm) break;
      auto lg = legalMoves(side); if (std::find(lg.begin(), lg.end(), tm) == lg.end()) break;
      line.push_back(tm); mv = tm;
    }
    for (int k = (int)und.size() - 1; k >= 0; k--) unmake(und[k].first, und[k].second);
    return line;
  }
  // Search with a narrow window around a guess, widening it when the result falls outside.
  template <class F> double asp(F f, bool hasG, double g) {
    if (!hasG || std::fabs(g) > MATE - 500) return f(-(double)INF, (double)INF);
    double w = 20, a = g - w, b = g + w;
    for (;;) { double v = f(a, b); if (v > a && v < b) return v; w *= 4; if (w > 600) return f(-(double)INF, (double)INF);
      if (v <= a) a = v - w; else b = v + w; }
  }
  int win(double x, bool up) { if (x <= -INF) return -INF; if (x >= INF) return INF; return up ? (int)std::ceil(x) : (int)std::floor(x); }
  // Value of one root move with window (lo,hi). A face-down piece is tried as every face it may turn out to be.
  double rootMove(RootMove& x, int s, int depth, double lo, double hi) {
    int m = x.m, p = B[m >> 7], t = m & 127; sp = 0;
    auto plain = [&](double a, double b) { int u = make(m); int v = -search(1 - s, depth - 1, -win(b, true), -win(a, false), 1, true); unmake(m, u); return (double)v; };
    if ((p & 15) >= 10) {
      const int* pool = rq->pool[p >> 4]; std::vector<int> tys; for (int ty = 2; ty <= 7; ty++) if (pool[ty] > 0) tys.push_back(ty);
      if (tys.empty()) return plain(lo, hi);
      auto one = [&](int ty) { return [&, ty](double a, double b) {
        int u = make(m); setSq(t, (p & 16) | ty); sp = 0;
        int v = -search(1 - s, depth - 1, -win(b, true), -win(a, false), 1, true);
        setSq(t, (p & 16) | UNK); unmake(m, u); return (double)v; }; };
      if (rq->choose) {
        std::sort(tys.begin(), tys.end(), [&](int a, int b) { return (x.has[b] ? x.tv[b] : 0) < (x.has[a] ? x.tv[a] : 0); });
        double bmax = -INF; int bty = 0;
        for (int ty : tys) { double a = std::max(lo, bmax); double v = one(ty)(a, hi); if (v > bmax) { bmax = v; bty = ty; } x.tv[ty] = v; x.has[ty] = true; }
        x.ty = bty; return bmax;
      }
      double sum = 0, bmax = -INF; int cnt = 0, bty = 0, tot = 0; for (int ty : tys) tot += pool[ty];
      std::stable_sort(tys.begin(), tys.end(), [&](int a, int b) { return pool[b] < pool[a]; });
      for (size_t k = 0; k < tys.size(); k++) {
        int ty = tys[k]; double v = asp(one(ty), x.has[ty], x.tv[ty]); x.tv[ty] = v; x.has[ty] = true;
        int c = pool[ty]; sum += c * v; cnt += c; if (v > bmax) { bmax = v; bty = ty; }
        // stop early when even optimistic values for the faces not yet tried cannot lift the average above lo
        if (lo > -INF && k + 1 < tys.size()) {
          double opt = sum; bool open = false;
          for (size_t j = k + 1; j < tys.size(); j++) { int t2 = tys[j]; if (!x.has[t2] || std::fabs(x.tv[t2]) > MATE - 500) { open = true; break; } opt += pool[t2] * (x.tv[t2] + HMARG); }
          if (!open && opt / tot <= lo) { x.ty = bty; return opt / tot; }
        }
      }
      x.ty = bty; return sum / cnt;
    }
    return plain(lo, hi);
  }
};

// The WebAssembly build for the website runs in one worker without shared memory: one thread only.
#ifdef __EMSCRIPTEN__
constexpr bool kSingleThread = true;
constexpr int kTTBits = 20;  // 16 MB, phones included
#else
constexpr bool kSingleThread = false;
constexpr int kTTBits = 21;
#endif
int defaultThreads() { if (kSingleThread) return 1; int n = (int)std::thread::hardware_concurrency(); return n < 1 ? 1 : n > 64 ? 64 : n; }

// TT persists between requests (cleared on each), sized once.
Shared& shared() { static Shared s; return s; }

struct Out { int m = -1, ty = 0, depth = 0; double score = 0; long long nodes = 0; };

Out think(const Req& rq, const std::function<void(const std::string&)>& emit) {
  buildTables();
  Shared& sh = shared();
  sh.tt.init(kTTBits);
  sh.stop = false;
  auto t0 = std::chrono::steady_clock::now();
  sh.deadline = t0 + std::chrono::milliseconds(rq.time);
  int nth = kSingleThread ? 1 : rq.threads > 0 ? rq.threads : defaultThreads();
  std::vector<std::unique_ptr<Searcher>> th;
  for (int i = 0; i < nth; i++) { auto s = std::make_unique<Searcher>(); s->sh = &sh; s->rq = &rq; s->load(); th.push_back(std::move(s)); }
  Searcher& M = *th[0];
  int s = rq.side;
  std::mt19937_64 rng((uint64_t)std::chrono::high_resolution_clock::now().time_since_epoch().count());
  std::uniform_real_distribution<double> U(0, 1);
  std::vector<RootMove> root;
  for (int m : M.legalMoves(s)) { RootMove x; x.m = m; x.n = rq.noise ? U(rng) * rq.noise : 0; root.push_back(x); }
  Out out;
  if (root.empty()) return out;
  if (root.size() == 1) { out.m = root[0].m; return out; }
  int vary = rq.vary && rq.ply < rq.varyPly ? rq.vary : 0, K1 = rq.analyze ? std::max(1, rq.multi) : 1;
  auto elapsed = [&] { return (int)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count(); };
  auto totalNodes = [&] { long long n = 0; for (auto& t : th) n += t->nodes; return n; };
  int best = root[0].m, bestTy = 0, bestDepth = 0; double bestScore = 0;
  std::vector<RootMove> snap, prev; bool haveSnap = false;

  // Iterative deepening. The first (best so far) root move is searched by the main thread; the rest
  // are handed out to all threads, each with its own board, sharing the transposition table.
  // A root move only has to beat the threshold known when it starts, so the order they finish in
  // does not change the result.
  for (int depth = 1; depth <= rq.maxDepth; depth++) {
    std::vector<RootMove*> done;
    std::mutex mu;
    auto thr = [&]() -> double {
      if ((int)done.size() < K1) return -INF;
      std::vector<double> vs; for (auto* x : done) vs.push_back(x->v); std::sort(vs.begin(), vs.end(), std::greater<double>());
      double t = vs[K1 - 1]; if (vary) t = std::min(t, vs[0] - vary - 1); return t; };
    bool stopped = false;
    try {
      RootMove& x = root[0];
      double v = M.asp([&](double a, double b) { return M.rootMove(x, s, depth, a, b); }, depth > 1, x.v - x.n);
      x.v = v + x.n; done.push_back(&x);
      // the best move just dropped hard at this depth: take up to twice the time to finish the depth
      if (!rq.analyze && depth > 1 && x.v < bestScore - 30) {
        auto ext = t0 + std::chrono::milliseconds(rq.time * 2); if (ext > sh.deadline) sh.deadline = ext; }
    } catch (Stop&) { stopped = true; }
    if (!stopped) {
      std::atomic<size_t> next{1};
      std::atomic<bool> hit{false};
      auto work = [&](Searcher& S) {
        try {
          for (;;) {
            size_t i = next++; if (i >= root.size()) break;
            RootMove& x = root[i]; double T;
            { std::lock_guard<std::mutex> lk(mu); T = thr(); }
            double lo = T <= -INF ? -(double)INF : std::floor(T - x.n), v;
            if (lo <= -INF) v = S.rootMove(x, s, depth, -INF, INF);
            else { v = S.rootMove(x, s, depth, lo, lo + 1); if (v > lo) v = S.rootMove(x, s, depth, lo, INF); }
            std::lock_guard<std::mutex> lk(mu); x.v = v + x.n; done.push_back(&x);
          }
        } catch (Stop&) { hit = true; sh.stop = true; }
      };
      std::vector<std::thread> pool;
      for (int k = 1; k < nth && k < (int)root.size(); k++) pool.emplace_back([&, k] { work(*th[k]); });
      work(M);
      for (auto& t : pool) t.join();
      stopped = hit;
    }
    if (stopped) {
      if (!done.empty() && done[0] == &root[0]) {
        RootMove* b = done[0]; for (auto* x : done) if (x->v > b->v) b = x;
        // the old best just dropped hard (e.g. now seen to be mated): moves not searched again keep their
        // previous value, so do not pick a move just found to lose
        if (depth > 1 && root[0].v < bestScore - 30)
          for (auto& x : root) if (std::find(done.begin(), done.end(), &x) == done.end() && x.v > b->v) b = &x;
        best = b->m; bestTy = b->ty; bestScore = b->v;
      }
      break;
    }
    std::stable_sort(root.begin(), root.end(), [](const RootMove& a, const RootMove& b) { return a.v > b.v; });
    best = root[0].m; bestTy = root[0].ty; bestDepth = depth; bestScore = root[0].v;
    prev = snap; snap = root; haveSnap = true;
    if (rq.analyze) {
      json::Writer w; w.beginObj(); w.key("id").num(rq.id); w.key("info").boolean(true); w.key("depth").num(depth);
      w.key("nodes").num((double)totalNodes()); w.key("ms").num(elapsed()); w.key("lines").beginArr();
      for (int k = 0; k < K1 && k < (int)root.size(); k++) {
        w.beginObj(); w.key("m").num(root[k].m); w.key("v").num(root[k].v); w.key("pv").beginArr();
        for (int mv : M.pvOf(root[k].m, s)) w.num(mv);
        w.endArr(); w.endObj();
      }
      w.endArr(); w.endObj(); emit(w.str());
    }
    if (std::fabs(bestScore) > MATE - 300) break;
    if (!rq.analyze && elapsed() > rq.time * 0.5) break;
  }
  out.nodes = totalNodes();
  // opening: pick at random among moves close to the best, so games differ
  // compare values from the same completed depth only; if a partial depth changed the best move, play it
  if (vary && haveSnap && best == snap[0].m && std::fabs(snap[0].v) < MATE - 300) {
    // a candidate must be close to the best at both of the last two depths, not just thanks to a shallow search
    double top = snap[0].v, ptop = prev.empty() ? 0 : prev[0].v;
    auto ok = [&](int m) { if (prev.empty()) return true; for (auto& y : prev) if (y.m == m) return y.v >= ptop - vary; return false; };
    std::vector<RootMove> cand; for (auto& x : snap) if (x.v >= top - vary && ok(x.m)) cand.push_back(x);
    if (cand.size() > 1) {
      double tw = 0; std::vector<double> w; for (auto& x : cand) { double k = std::exp((x.v - top) / (vary / 2.0)); tw += k; w.push_back(k); }
      double r = U(rng) * tw; RootMove pick = cand[0];
      for (size_t i = 0; i < cand.size(); i++) { r -= w[i]; if (r <= 0) { pick = cand[i]; break; } }
      out.m = pick.m; out.ty = pick.ty; out.depth = bestDepth; out.score = pick.v; return out;
    }
  }
  out.m = best; out.depth = bestDepth; out.score = bestScore;
  for (auto& x : root) if (x.m == best) out.ty = x.ty;
  if (!out.ty) out.ty = bestTy;
  return out;
}

Req parseReq(const json::Value& d) {
  Req r;
  r.id = (int)d["id"].num();
  const auto& b = d["board"]; for (int i = 0; i < 90 && i < (int)b.size(); i++) r.board[i] = (int)b[i].num();
  r.side = (int)d["side"].num(); r.ply = (int)d["ply"].num();
  for (int s = 0; s < 2; s++) { const auto& p = d["pool"][s]; for (int t = 0; t < 8 && t < (int)p.size(); t++) r.pool[s][t] = (int)p[t].num(); }
  for (int s = 0; s < 2; s++) r.hv[s] = d["hv"][s].num(30);
  r.choose = d["choose"].truthy(); r.analyze = d["analyze"].truthy();
  r.multi = (int)d["multi"].num(3); r.time = (int)d["time"].num(1000); r.maxDepth = (int)d["maxDepth"].num(60);
  r.noise = d["noise"].num(0); r.vary = (int)d["vary"].num(0); r.varyPly = (int)d["varyPly"].num(0);
  r.threads = (int)d["threads"].num(0);
  const auto& hs = d["hist"];
  for (size_t k = 0; k < hs.size(); k++) {
    std::array<int, 90> bb{}; const auto& hb = hs[k]["b"]; for (int i = 0; i < 90 && i < (int)hb.size(); i++) bb[i] = (int)hb[i].num();
    r.histB.push_back(bb); r.histChk.push_back(hs[k]["chk"].truthy() ? 1 : 0);
  }
  if (r.maxDepth > 60) r.maxDepth = 60;
  return r;
}

}  // namespace

int hardwareThreads() { return defaultThreads(); }

void handle(const std::string& requestJson, const std::function<void(const std::string&)>& emit, std::atomic<bool>* stop) {
  static std::mutex mu;  // one search at a time
  std::lock_guard<std::mutex> lk(mu);
  json::Value d = json::parse(requestJson);
  Req rq = parseReq(d);
  shared().ext = stop;
  Out o = think(rq, emit);
  shared().ext = nullptr;
  json::Writer w; w.beginObj(); w.key("id").num(rq.id); w.key("m").num(o.m);
  if (o.m >= 0) { w.key("ty").num(o.ty); w.key("depth").num(o.depth); w.key("score").num(o.score); w.key("nodes").num((double)o.nodes); }
  w.endObj(); emit(w.str());
}

}  // namespace ctu
