/**
 * @file benchmark.cpp
 * @brief Benchmark program: solves seeded random positions with BitBully or
 *        with the reference solver and writes one CSV row per solve.
 *
 * The reference solver is Pascal Pons' solver in `thirdParty/connect4`
 * (strong solve, no opening book).
 *
 * `scripts/bench_compare.py` builds this program once per BitBully version
 * (see `bench/CMakeLists.txt`), so that every version runs exactly the same
 * benchmark code, and runs the versions alternately. The program can also be
 * used on its own.
 *
 * Positions: `--count` positions with `--nply` stones each, created by
 * `Board::randomBoard(nply, true, seed)` for seed = `--seed`, `--seed` + 1,
 * and so on. A seed gives the same position on every platform, and the player
 * to move can never win at once.
 *
 * Options:
 *  - `--nply N`    stones per position (default 8)
 *  - `--count N`   number of positions (default 10)
 *  - `--seed S`    seed of the first position (default 0)
 *  - `--solver X`  `bitbully`, `reference`, or `both` (default `both`;
 *                  with `both` the program stops with an error if the
 *                  scores differ)
 *  - `--repeat R`  solve each position R times (default 1)
 *  - `--warmup S`  before measuring, solve throwaway positions for S seconds
 *                  (default 0.2), so the first measured solve doesn't pay for
 *                  a cold start: CPU clock, caches, branch predictors
 *  - `--output F`  CSV file (default: standard output)
 *  - `--serve`     instead of `--nply`, `--count` and `--seed`: read one
 *                  request `nply seed repeat` per line from standard input,
 *                  answer with one CSV row per solve (no header) and flush.
 *                  scripts/bench_compare.py keeps one such process per
 *                  version running and hands them the positions in turn, so
 *                  that the versions solve each position moments apart.
 *  - `--info`      print compiler information as JSON and exit
 *
 * Every solve starts with an empty transposition table and a node counter of
 * zero. Clearing the table is not timed. CSV columns:
 * `solver,nply,seed,rep,moves,score,nodes,seconds` (`moves` uses the columns
 * 0 to 6).
 *
 * Only a small, stable part of the BitBully API is used (`randomBoard`,
 * `mtdf`, `resetTranspositionTable`, `resetNodeCounter`, `getNodeCounter`), so
 * that older versions can be built with this program, too.
 */
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <thirdParty/connect4/Solver.hpp>
#include <vector>

#include "BitBully.h"
#include "Board.h"

namespace {

using Clock = std::chrono::steady_clock;

/// Result of one solve.
struct Result {
  int score;
  uint64_t nodes;
  double seconds;
};

Result solveBitBully(BitBully::BitBully& bb, const BitBully::Board& b) {
  bb.resetTranspositionTable();  // not timed
  bb.resetNodeCounter();
  const auto start = Clock::now();
  const int score = bb.mtdf(b, 0);
  const auto end = Clock::now();
  return {score, static_cast<uint64_t>(bb.getNodeCounter()),
          std::chrono::duration<double>(end - start).count()};
}

Result solveReference(GameSolver::Connect4::Solver& solver,
                      const GameSolver::Connect4::Position& P) {
  solver.reset();  // empties the table and the node counter; not timed
  const auto start = Clock::now();
  const int score = solver.solve(P, false);
  const auto end = Clock::now();
  return {score, static_cast<uint64_t>(solver.getNodeCount()),
          std::chrono::duration<double>(end - start).count()};
}

std::string compilerName() {
#if defined(__clang__)
  return std::string("clang ") + __clang_version__;
#elif defined(__GNUC__)
  return std::string("gcc ") + __VERSION__;
#elif defined(_MSC_VER)
  return "msvc " + std::to_string(_MSC_FULL_VER);
#else
  return "unknown";
#endif
}

std::string jsonString(const std::string& s) {
  std::string result = "\"";
  for (const char c : s) {
    if (c == '"' || c == '\\') result += '\\';
    result += c;
  }
  return result + "\"";
}

void printInfo() {
#if defined(_MSVC_LANG)
  const long cplusplus = _MSVC_LANG;
#else
  const long cplusplus = __cplusplus;
#endif
#if defined(NDEBUG)
  const bool ndebug = true;
#else
  const bool ndebug = false;
#endif
  std::cout << "{\"compiler\": " << jsonString(compilerName())
            << ", \"cplusplus\": " << cplusplus
            << ", \"ndebug\": " << (ndebug ? "true" : "false")
            << ", \"pointer_bits\": " << 8 * sizeof(void*) << "}\n";
}

[[noreturn]] void fail(const std::string& message) {
  std::cerr << "benchmark: " << message << "\n";
  std::exit(2);
}

/// The reference solver's position for a move list (columns 0..6).
GameSolver::Connect4::Position referencePosition(
    const std::vector<int>& moveList) {
  std::string refMoves;  // columns 1..7, as the reference solver expects
  for (const int mv : moveList) refMoves += static_cast<char>('1' + mv);
  GameSolver::Connect4::Position P;
  if (P.play(refMoves) != moveList.size())
    fail("the reference solver rejected the position " + refMoves +
         " (columns 1..7)");
  return P;
}

/// Warm-up positions: 12 stones (solved in about 1 to 100 ms), with seeds
/// that scripts/bench_compare.py never measures.
constexpr int WARMUP_NPLY = 12;
constexpr uint64_t WARMUP_FIRST_SEED = 3'000'000;

/// Solve throwaway positions until @p seconds have passed. Nothing is written.
void warmUp(const double seconds, BitBully::BitBully* bitbully,
            GameSolver::Connect4::Solver* reference) {
  const auto start = Clock::now();
  for (uint64_t seed = WARMUP_FIRST_SEED;
       std::chrono::duration<double>(Clock::now() - start).count() < seconds;
       ++seed) {
    const auto [board, moveList] =
        BitBully::Board::randomBoard(WARMUP_NPLY, true, seed);
    if (bitbully) solveBitBully(*bitbully, board);
    if (reference) solveReference(*reference, referencePosition(moveList));
  }
}

}  // namespace

int main(const int argc, const char* const argv[]) {
  int nPly = 8;
  int count = 10;
  uint64_t firstSeed = 0;
  int repeat = 1;
  double warmupSeconds = 0.2;
  bool serve = false;
  std::string solverName = "both";
  std::string outputPath;

  for (int i = 1; i < argc; ++i) {
    const std::string key = argv[i];
    if (key == "--info") {
      printInfo();
      return 0;
    }
    if (key == "--serve") {
      serve = true;
      continue;
    }
    if (i + 1 >= argc) fail("missing value for " + key);
    const std::string value = argv[++i];
    try {
      if (key == "--nply") {
        nPly = std::stoi(value);
      } else if (key == "--count") {
        count = std::stoi(value);
      } else if (key == "--seed") {
        firstSeed = std::stoull(value);
      } else if (key == "--repeat") {
        repeat = std::stoi(value);
      } else if (key == "--warmup") {
        warmupSeconds = std::stod(value);
      } else if (key == "--solver") {
        solverName = value;
      } else if (key == "--output") {
        outputPath = value;
      } else {
        fail("unknown option " + key);
      }
    } catch (const std::exception&) {
      fail("invalid value for " + key + ": " + value);
    }
  }
  if (nPly < 0 || nPly > BitBully::Board::N_COLUMNS * BitBully::Board::N_ROWS)
    fail("--nply must be between 0 and 42");
  if (count < 0 || repeat < 1) fail("--count must be >= 0, --repeat >= 1");
  if (!(warmupSeconds >= 0)) fail("--warmup must be >= 0");
  const bool runBitBully = solverName == "bitbully" || solverName == "both";
  const bool runReference = solverName == "reference" || solverName == "both";
  if (!runBitBully && !runReference)
    fail("--solver must be bitbully, reference, or both");

  std::ofstream file;
  if (!outputPath.empty() && !serve) {
    file.open(outputPath);
    if (!file) fail("cannot open " + outputPath);
  }
  std::ostream& out = file.is_open() ? file : std::cout;
  if (!serve) out << "solver,nply,seed,rep,moves,score,nodes,seconds\n";

  // Each solver keeps a large transposition table, so create only what runs.
  std::unique_ptr<BitBully::BitBully> bitbully;
  std::unique_ptr<GameSolver::Connect4::Solver> reference;
  if (runBitBully) bitbully = std::make_unique<BitBully::BitBully>();
  if (runReference)
    reference = std::make_unique<GameSolver::Connect4::Solver>();
  if (count > 0 || serve)
    warmUp(warmupSeconds, bitbully.get(), reference.get());

  // Solve one position `repeat` times with each solver that runs, writing one
  // row per solve. Returns false if the solvers disagree on the score.
  const auto solvePosition = [&](const int nPly, const uint64_t seed,
                                 const int repeat) {
    const auto [board, moveList] =
        BitBully::Board::randomBoard(nPly, true, seed);
    std::string moves;  // columns 0..6, as in the BitBully API
    for (const int mv : moveList) moves += static_cast<char>('0' + mv);
    const auto P = referencePosition(moveList);

    const auto writeRow = [&](const char* solver, const int rep,
                              const Result& r) {
      out << solver << ',' << nPly << ',' << seed << ',' << rep << ',' << moves
          << ',' << r.score << ',' << r.nodes << ',' << std::fixed
          << std::setprecision(9) << r.seconds << '\n';
    };
    for (int rep = 0; rep < repeat; ++rep) {
      int scoreBitBully = 0;
      if (runBitBully) {
        const auto r = solveBitBully(*bitbully, board);
        writeRow("bitbully", rep, r);
        scoreBitBully = r.score;
      }
      if (runReference) {
        const auto r = solveReference(*reference, P);
        writeRow("reference", rep, r);
        if (runBitBully && r.score != scoreBitBully) {
          std::cerr << "benchmark: scores differ for " << moves << ": BitBully "
                    << scoreBitBully << ", reference " << r.score << "\n";
          return false;
        }
      }
    }
    return true;
  };

  if (serve) {
    std::string line;
    while (std::getline(std::cin, line)) {
      std::istringstream request(line);
      int requestPly = 0;
      uint64_t requestSeed = 0;
      int requestRepeat = 0;
      if (!(request >> requestPly >> requestSeed >> requestRepeat) ||
          requestPly < 0 ||
          requestPly > BitBully::Board::N_COLUMNS * BitBully::Board::N_ROWS ||
          requestRepeat < 1)
        fail("invalid request: " + line);
      if (!solvePosition(requestPly, requestSeed, requestRepeat)) return 1;
      out.flush();
    }
    return 0;
  }

  for (int i = 0; i < count; ++i) {
    if (!solvePosition(nPly, firstSeed + static_cast<uint64_t>(i), repeat))
      return 1;
  }
  out.flush();
  return 0;
}
