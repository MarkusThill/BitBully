// Opening Book and transposition table could be the same table?
// TODO: Simple neural net for move ordering? input board, output: 7-dim vector
// TODO: Use a simple logger. Use glog of google...
// TODO: Log computation times using a software version into a txt file...
// TODO: Play n games against a random (or more advanced) player: It has to win
// every single game! ...
#include <chrono>
#include <numeric>
#include <random>  // For C++11/C++17 random library

#include "Board.h"
#include "Solver.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

#ifdef _WIN32  // Check if we're on a Windows platform
using Clock = std::chrono::steady_clock;  // Use steady_clock on Windows
#else
using Clock = std::chrono::high_resolution_clock;  // Use high_resolution_clock
                                                   // on other platforms
#endif

using ::testing::ElementsAre;
using ::testing::UnorderedElementsAreArray;

class BoardTest : public ::testing::Test {
 protected:
  void SetUp() override {}

  void TearDown() override {}

  ~BoardTest() override = default;
};

TEST_F(BoardTest, getMask) {
  auto mask = BitBully::getMask({0, 1});
  EXPECT_EQ(mask, UINT64_C(3));
  mask = BitBully::getMask({0, 1, 2});
  EXPECT_EQ(mask, UINT64_C(7));
  mask = BitBully::getMask({});
  EXPECT_EQ(mask, UINT64_C(0));
  mask = BitBully::getMask({31});
  EXPECT_EQ(mask, UINT64_C(2147483648));
  mask = BitBully::getMask({63});
  EXPECT_EQ(mask, UINT64_C(9223372036854775808));
  mask = BitBully::getMask({64});
  EXPECT_EQ(mask, UINT64_C(0));
}

TEST_F(BoardTest, setBoard) {
  using B = BitBully::Board;

  // Empty board
  ASSERT_TRUE(B().setBoard(std::vector<int>{}));

  // First row
  ASSERT_TRUE(B().setBoard(std::vector{0, 1, 2, 3, 4, 5, 6}));

  // Fill one column
  ASSERT_TRUE(B().setBoard(std::vector(6, 3)));

  // Column index too large
  ASSERT_FALSE(B().setBoard(std::vector{0, 1, 7, 2}));

  // negative column index
  ASSERT_FALSE(B().setBoard(std::vector{0, 1, -1, 2}));

  // Too many moves into one column
  ASSERT_FALSE(B().setBoard(std::vector(7, 3)));

  // Move Sequence 1:
  auto b = B();
  ASSERT_TRUE(b.setBoard(std::vector{0, 1, 2, 3, 4, 5, 6}));

  B::TBoardArray arr = {{{1, 0, 0, 0, 0, 0},  //
                         {2, 0, 0, 0, 0, 0},  //
                         {1, 0, 0, 0, 0, 0},  //
                         {2, 0, 0, 0, 0, 0},  //
                         {1, 0, 0, 0, 0, 0},  //
                         {2, 0, 0, 0, 0, 0},  //
                         {1, 0, 0, 0, 0, 0}}};

  auto bExpected = B();
  ASSERT_TRUE(bExpected.setBoard(arr));
  ASSERT_TRUE(bExpected == b);

  // Move Sequence 2:
  b = B();
  ASSERT_TRUE(b.setBoard(std::vector(6, 6)));

  arr = {{{0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {1, 2, 1, 2, 1, 2}}};

  bExpected = B();
  ASSERT_TRUE(bExpected.setBoard(arr));
  ASSERT_TRUE(bExpected == b);

  // Move Sequence 3:
  b = B();
  ASSERT_FALSE(b.setBoard(std::vector(7, 6)));

  arr = {{{0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0}}};

  bExpected = B();
  ASSERT_TRUE(bExpected.setBoard(arr));
  ASSERT_TRUE(bExpected == b);
}

TEST_F(BoardTest, setBoardT) {
  using B = BitBully::Board;
  B b, bExpected;

  B::TBoardArray arr = {{{2, 1, 2, 2, 2, 1},  //
                         {2, 1, 1, 2, 1, 1},  //
                         {1, 2, 2, 1, 1, 2},  //
                         {1, 1, 2, 1, 2, 2},  //
                         {1, 2, 2, 1, 1, 0},  //
                         {2, 1, 1, 2, 2, 1},  //
                         {2, 1, 1, 2, 1, 2}}};

  B::TBoardArrayT arrT = {{
      {1, 1, 2, 2, 0, 1, 2},  //
      {2, 1, 1, 2, 1, 2, 1},  //
      {2, 2, 1, 1, 1, 2, 2},  //
      {2, 1, 2, 2, 2, 1, 1},  //
      {1, 1, 2, 1, 2, 1, 1},  //
      {2, 2, 1, 1, 1, 2, 2}   //
  }};  //

  ASSERT_TRUE(b.setBoard(arrT));
  ASSERT_TRUE(bExpected.setBoard(arr));
  ASSERT_EQ(b, bExpected);

  //
  ASSERT_TRUE(bExpected.setBoard(std::vector{3, 3, 3, 3, 3, 3}));
  arrT = {{
      {0, 0, 0, 2, 0, 0, 0},  //
      {0, 0, 0, 1, 0, 0, 0},  //
      {0, 0, 0, 2, 0, 0, 0},  //
      {0, 0, 0, 1, 0, 0, 0},  //
      {0, 0, 0, 2, 0, 0, 0},  //
      {0, 0, 0, 1, 0, 0, 0}   //
  }};
  ASSERT_TRUE(b.setBoard(arrT));
  ASSERT_EQ(b, bExpected);

  //
  ASSERT_TRUE(
      bExpected.setBoard(std::vector{3, 3, 0, 0, 3, 3, 0, 0, 3, 3, 0, 0}));
  arrT = {{
      {2, 0, 0, 2, 0, 0, 0},  //
      {1, 0, 0, 1, 0, 0, 0},  //
      {2, 0, 0, 2, 0, 0, 0},  //
      {1, 0, 0, 1, 0, 0, 0},  //
      {2, 0, 0, 2, 0, 0, 0},  //
      {1, 0, 0, 1, 0, 0, 0}   //
  }};
  ASSERT_TRUE(b.setBoard(arrT));
  ASSERT_EQ(b, bExpected);

  //
  ASSERT_TRUE(bExpected.setBoard("330055330055330055"));
  arrT = {{
      {2, 0, 0, 2, 0, 2, 0},  //
      {1, 0, 0, 1, 0, 1, 0},  //
      {2, 0, 0, 2, 0, 2, 0},  //
      {1, 0, 0, 1, 0, 1, 0},  //
      {2, 0, 0, 2, 0, 2, 0},  //
      {1, 0, 0, 1, 0, 1, 0}   //
  }};
  ASSERT_TRUE(b.setBoard(arrT));
  ASSERT_EQ(b, bExpected);

  //
  ASSERT_TRUE(bExpected.setBoard("3300553300553300551211111"));
  arrT = {{
      {2, 1, 0, 2, 0, 2, 0},  //
      {1, 2, 0, 1, 0, 1, 0},  //
      {2, 1, 0, 2, 0, 2, 0},  //
      {1, 2, 0, 1, 0, 1, 0},  //
      {2, 1, 0, 2, 0, 2, 0},  //
      {1, 1, 2, 1, 0, 1, 0}   //
  }};
  ASSERT_TRUE(b.setBoard(arrT));
  ASSERT_EQ(b, bExpected);
}

TEST_F(BoardTest, setBoardString) {
  using B = BitBully::Board;

  const auto emptyBoard = B();

  // Empty Move Sequence:
  auto b = B();
  ASSERT_TRUE(b.setBoard(""));
  ASSERT_EQ(b.countTokens(), 0);
  ASSERT_EQ(b.movesLeft(), 42);
  ASSERT_EQ(b, emptyBoard);

  B::TBoardArray arr = {{{1, 0, 0, 0, 0, 0},  //
                         {2, 0, 0, 0, 0, 0},  //
                         {1, 0, 0, 0, 0, 0},  //
                         {2, 0, 0, 0, 0, 0},  //
                         {1, 0, 0, 0, 0, 0},  //
                         {2, 0, 0, 0, 0, 0},  //
                         {1, 0, 0, 0, 0, 0}}};

  // Accepted sequences
  ASSERT_TRUE(b.setBoard("333333"));
  ASSERT_TRUE(b.setBoard("000000"));
  ASSERT_TRUE(b.setBoard("666666"));
  ASSERT_TRUE(b.setBoard("012345601234560123456"));

  // A valid sequence
  auto bExpected = B();
  ASSERT_TRUE(b.setBoard("0123456"));
  ASSERT_TRUE(bExpected.setBoard(arr));
  ASSERT_TRUE(bExpected == b);
  ASSERT_EQ(bExpected, b);

  // Out of bounds
  ASSERT_FALSE(b.setBoard("1237012"));
  ASSERT_TRUE(bExpected == b);
  ASSERT_EQ(bExpected, b);

  // Random chars
  ASSERT_FALSE(b.setBoard("123a012"));
  ASSERT_FALSE(b.setBoard("§123"));
  ASSERT_FALSE(b.setBoard("12°3"));
  ASSERT_FALSE(b.setBoard("-0123"));
  ASSERT_FALSE(b.setBoard("-123"));
  ASSERT_TRUE(bExpected == b);
  ASSERT_EQ(bExpected, b);

  // Exceeding height
  ASSERT_FALSE(b.setBoard("0000000"));
  ASSERT_FALSE(b.setBoard("0123456666666"));
  ASSERT_TRUE(bExpected == b);
  ASSERT_EQ(bExpected, b);

  // Move 6 tokens into column 3
  arr = {{{0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {1, 2, 1, 2, 1, 2},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0}}};
  bExpected = B();
  ASSERT_TRUE(b.setBoard("333333"));
  ASSERT_TRUE(bExpected.setBoard(arr));
  ASSERT_TRUE(bExpected == b);
  ASSERT_EQ(bExpected, b);
}

/* [ *,  *,  *,  *,  *,  *,  *]
 * [ *,  *,  *,  *,  *,  *,  *]
 * [ *,  *,  *,  *,  *,  *,  *]
 * [ 5, 14, 23, 32, 41, 50, 59],
 * [ 4, 13, 22, 31, 40, 49, 58],
 * [ 3, 12, 21, 30, 39, 48, 57],
 * [ 2, 11, 20, 29, 38, 47, 56],
 * [ 1, 10, 19, 28, 37, 46, 55],
 * [ 0,  9, 18, 27, 36, 45, 54]
 */
TEST_F(BoardTest, isIllegalBit) {
  const std::vector<std::pair<int, int>> legal_ranges = {
      {0, 5}, {9, 14}, {18, 23}, {27, 32}, {36, 41}, {45, 50}, {54, 59}};
  for (int i = 0; i < 64; i++) {  // Assuming 64-bit board
    bool expected_illegal = true;
    for (const auto& [fst, snd] : legal_ranges) {
      if (i >= fst && i <= snd) {
        expected_illegal = false;
        break;
      }
    }
    EXPECT_EQ(BitBully::isIllegalBit(i), expected_illegal)
        << "Bit " << i << " did not match expected legality.";
  }
}

TEST_F(BoardTest, canWin) {
  using B = BitBully::Board;
  using time_point = std::chrono::time_point<Clock>;
  using duration = std::chrono::duration<float>;

  // Fixed seed, so that a failure can be reproduced.
  std::mt19937 gen(12345);

  // Define a uniform distribution
  std::uniform_int_distribution<> distrib(0, B::N_COLUMNS - 1);

  float time1 = 0.0F, time2 = 0.0F;
  uint64_t counter = UINT64_C(0);
  for (auto i = 0; i < 10000; i++) {
    B b;
    GameSolver::Connect4::Position P;
    for (auto j = 0; j < B::N_COLUMNS * B::N_ROWS; ++j) {
      time_point tstart = Clock::now();
      auto result1 = P.canWinNext();
      time_point tend = Clock::now();
      float d = duration(tend - tstart).count();
      time1 += d;

      tstart = Clock::now();
      auto result2 = b.canWin();
      tend = Clock::now();
      d = duration(tend - tstart).count();
      time2 += d;

      ASSERT_EQ(result1, result2);
      counter++;
      int randColumn = distrib(gen);
      while (!P.canPlay(randColumn)) randColumn = distrib(gen);

      // Check before playing: no moves are accepted after a win.
      const bool wins = P.isWinningMove(randColumn);
      ASSERT_TRUE(b.play(randColumn));
      P.playCol(randColumn);

      if (wins) {
        break;
      }
    }
  }

  std::cout << "Time Pons: " << time1 << ". Time Mine: " << time2 << std::endl;
  std::cout << "Pos./s Pons: " << static_cast<double>(counter) / time1
            << ". Pos./s Mine: " << static_cast<double>(counter) / time2
            << std::endl;
}

TEST_F(BoardTest, canWin2) {
  using B = BitBully::Board;

  // Fixed seed, so that a failure can be reproduced.
  std::mt19937 gen(12345);

  // Define a uniform distribution
  std::uniform_int_distribution<> distrib(0, B::N_COLUMNS - 1);

  for (auto i = 0; i < 5000; i++) {
    B b;
    GameSolver::Connect4::Position P;
    // Whole games up to a win, so not randomBoard(), which never plays a
    // winning move. The generator is seeded instead.
    for (auto j = 0; j < B::N_COLUMNS * B::N_ROWS; ++j) {
      const auto canWin = b.canWin();

      for (int x = 0; x < B::N_COLUMNS && canWin; ++x) {
        if (b.isLegalMove(x)) {
          ASSERT_EQ(P.isWinningMove(x), b.canWin(x));
        }
      }

      int randColumn = distrib(gen);
      while (!P.canPlay(randColumn)) randColumn = distrib(gen);

      // Check before playing: no moves are accepted after a win.
      const bool wins = P.isWinningMove(randColumn);
      ASSERT_TRUE(b.play(randColumn)) << randColumn;
      P.playCol(randColumn);

      if (wins) {
        break;
      }
    }
  }
}

TEST_F(BoardTest, hasWon) {
  using B = BitBully::Board;

  // Fixed seed, so that a failure can be reproduced.
  std::mt19937 gen(12345);

  // Define a uniform distribution
  std::uniform_int_distribution<> distrib(0, B::N_COLUMNS - 1);

  for (auto i = 0; i < 10000; i++) {
    B b;
    for (auto j = 0; j < B::N_COLUMNS * B::N_ROWS; ++j) {
      const auto canWin = b.canWin();
      for (int x = 0; x < B::N_COLUMNS && canWin; ++x) {
        if (b.canWin(x)) {
          ASSERT_TRUE(b.play(x));
          ASSERT_TRUE(b.hasWin()) << b.toString();
          break;
        }
      }
      if (canWin) break;

      ASSERT_FALSE(b.hasWin()) << b.toString();

      int randColumn = distrib(gen);
      while (!b.play(randColumn)) randColumn = distrib(gen);
    }
  }
}

namespace {
// Column-major 7x6 grid from bottom-up column contents.
BitBully::Board::TBoardArray makeGrid(
    std::initializer_list<std::vector<int32_t>> columns) {
  BitBully::Board::TBoardArray grid{};
  std::size_t c = 0;
  for (const auto& col : columns) {
    for (std::size_t r = 0; r < col.size(); ++r) grid[c][r] = col[r];
    ++c;
  }
  return grid;
}
}  // namespace

TEST_F(BoardTest, isValidWinningPositions) {
  using B = BitBully::Board;
  // Valid: the win was the last move.
  EXPECT_TRUE(B::isValid(makeGrid({{1, 1, 1, 1}, {2, 2, 2}})));
  EXPECT_TRUE(B::isValid(makeGrid({{1, 1, 1}, {2, 2, 2, 2}, {1}})));
  EXPECT_TRUE(B::isValid(makeGrid({{1, 1, 1, 1}, {2, 2, 2, 1}, {2}})));

  // Invalid: play continued after a win.
  EXPECT_FALSE(B::isValid(makeGrid({{1, 1, 1, 1}, {2, 2, 2, 2}})));
  EXPECT_FALSE(B::isValid(makeGrid({{1, 1, 1, 1}, {2, 2, 2}, {2}})));
  EXPECT_FALSE(B::isValid(makeGrid({{1, 1, 1}, {2, 2, 2, 2}, {1}, {1}})));
  EXPECT_FALSE(B::isValid(makeGrid({{1, 1, 1, 1, 1}, {2, 2, 2, 2}})));
  EXPECT_FALSE(
      B::isValid(makeGrid({{1, 2, 2}, {1, 2}, {1, 1, 2}, {1, 2, 1}, {2, 1}})));

  // One stone completing two lines at once is valid.
  B b;
  ASSERT_TRUE(b.play("52643253563530644"));
  ASSERT_TRUE(b.hasWin());
  EXPECT_TRUE(B::isValid(b.toArray()));
}

TEST_F(BoardTest, isValidAfterLegalPlay) {
  using B = BitBully::Board;
  // Every position reached by legal moves, including a win, is valid.
  for (uint64_t seed = 0; seed < 300; ++seed) {
    auto [b, moves] = B::randomBoard(static_cast<int>(seed % 41), false, seed);
    for (int col = 0; col < B::N_COLUMNS; ++col) {
      B next = b;
      if (!next.play(col)) continue;
      EXPECT_TRUE(B::isValid(next.toArray())) << next.toString();
    }
  }
}

TEST_F(BoardTest, randomBoardSeed) {
  using B = BitBully::Board;
  const auto [b1, moves1] = B::randomBoard(20, true, 123);
  const auto [b2, moves2] = B::randomBoard(20, true, 123);
  EXPECT_EQ(moves1, moves2);
  EXPECT_TRUE(b1 == b2);

  // mt19937_64 is fully specified, so a seed gives the same moves everywhere.
  EXPECT_THAT(moves1, ElementsAre(6, 0, 6, 0, 5, 0, 2, 2, 2, 1, 0, 1, 4, 6, 2,
                                  1, 6, 3, 5, 4));

  const auto [b3, moves3] = B::randomBoard(20, true, 124);
  EXPECT_NE(moves1, moves3);
}

TEST_F(BoardTest, toString) {
  using B = BitBully::Board;
  B b;

  /* Generated by: genSetBoard */
  B::TBoardArray arr = {{{2, 1, 2, 2, 2, 1},  //
                         {2, 1, 1, 2, 1, 1},  //
                         {1, 2, 2, 1, 1, 2},  //
                         {1, 1, 2, 1, 2, 2},  //
                         {1, 2, 2, 1, 1, 0},  //
                         {2, 1, 1, 2, 2, 1},  //
                         {2, 1, 1, 2, 1, 2}}};

  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 1);

  std::cout << b.toString();

  arr = {{{1, 1, 1, 2, 0, 0},  //
          {1, 2, 1, 2, 0, 0},  //
          {1, 2, 2, 1, 0, 0},  //
          {2, 1, 2, 1, 2, 1},  //
          {1, 1, 1, 2, 1, 0},  //
          {2, 2, 0, 0, 0, 0},  //
          {2, 2, 2, 1, 2, 1}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 11);
  std::cout << b.toString();
}

TEST_F(BoardTest, toArray) {
  using B = BitBully::Board;

  /* Generated by: genSetBoard */
  B b;
  B::TBoardArray arr{{{2, 0, 0, 0, 0, 0},  //
                      {1, 0, 0, 0, 0, 0},  //
                      {0, 0, 0, 0, 0, 0},  //
                      {1, 0, 0, 0, 0, 0},  //
                      {0, 0, 0, 0, 0, 0},  //
                      {2, 0, 0, 0, 0, 0},  //
                      {2, 1, 1, 2, 0, 0}}};

  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  /* Generated by: genSetBoard */
  arr = {{{1, 1, 0, 0, 0, 0},  //
          {2, 2, 1, 0, 0, 0},  //
          {2, 1, 2, 2, 1, 1},  //
          {1, 2, 1, 2, 2, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {1, 1, 2, 2, 1, 0},  //
          {2, 2, 2, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 0, 0, 0, 0, 0},  //
          {2, 1, 1, 0, 0, 0},  //
          {2, 1, 0, 0, 0, 0},  //
          {1, 2, 0, 0, 0, 0},  //
          {1, 2, 1, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 1, 2, 2, 2, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {2, 2, 1, 1, 0, 0},  //
          {2, 2, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 2, 1, 2, 0, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 2, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 1, 2, 1, 2, 1}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 1, 1, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {2, 1, 0, 0, 0, 0},  //
          {1, 2, 2, 1, 1, 0},  //
          {2, 1, 2, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 1, 2, 1, 0, 0},  //
          {2, 2, 1, 2, 0, 0},  //
          {1, 1, 1, 2, 2, 0},  //
          {2, 1, 2, 1, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 2, 1, 0, 0, 0},  //
          {1, 2, 2, 2, 1, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 1, 1, 2, 2, 1},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 2, 2, 1, 2, 2},  //
          {2, 1, 1, 2, 1, 2},  //
          {2, 2, 1, 2, 0, 0},  //
          {1, 1, 2, 1, 1, 2},  //
          {1, 1, 2, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 2, 0, 0, 0, 0},  //
          {2, 1, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {2, 2, 1, 1, 0, 0},  //
          {1, 1, 2, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 1, 2, 0, 0, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {1, 2, 1, 1, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {2, 2, 1, 0, 0, 0},  //
          {1, 2, 1, 2, 0, 0},  //
          {2, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 0, 0, 0, 0, 0},  //
          {2, 1, 1, 0, 0, 0},  //
          {1, 2, 2, 0, 0, 0},  //
          {1, 1, 1, 2, 2, 2},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 1, 2, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 1, 0, 0, 0, 0},  //
          {2, 2, 1, 1, 2, 1},  //
          {2, 2, 2, 0, 0, 0},  //
          {1, 1, 2, 1, 2, 1},  //
          {1, 1, 0, 0, 0, 0},  //
          {1, 2, 2, 0, 0, 0},  //
          {2, 2, 1, 2, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 0, 0, 0, 0, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {2, 1, 0, 0, 0, 0},  //
          {2, 2, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {1, 2, 2, 0, 0, 0},  //
          {2, 1, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{0, 0, 0, 0, 0, 0},  //
          {1, 1, 1, 2, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {2, 1, 1, 0, 0, 0},  //
          {2, 2, 2, 1, 0, 0},  //
          {1, 2, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 0, 0, 0, 0, 0},  //
          {2, 1, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 2, 2, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 2, 0, 0, 0, 0},  //
          {1, 2, 1, 1, 2, 1}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 1, 0, 0, 0, 0},  //
          {2, 2, 1, 1, 0, 0},  //
          {1, 2, 2, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 2, 2, 1, 2, 0},  //
          {1, 1, 1, 2, 2, 1},  //
          {2, 1, 2, 1, 1, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 1, 0, 0, 0, 0},  //
          {1, 2, 2, 1, 1, 1},  //
          {2, 0, 0, 0, 0, 0},  //
          {2, 1, 2, 2, 1, 2},  //
          {1, 1, 2, 0, 0, 0},  //
          {1, 2, 0, 0, 0, 0},  //
          {1, 2, 1, 2, 2, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 0, 0, 0, 0, 0},  //
          {2, 2, 1, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {1, 2, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 2, 1, 1, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 1, 2, 2, 0, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {1, 2, 0, 0, 0, 0},  //
          {2, 1, 2, 2, 0, 0},  //
          {1, 2, 1, 2, 2, 0},  //
          {1, 2, 1, 2, 0, 0},  //
          {2, 1, 1, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 1, 2, 2, 2, 1},  //
          {2, 1, 1, 2, 1, 1},  //
          {1, 2, 2, 1, 1, 2},  //
          {1, 1, 2, 1, 2, 2},  //
          {1, 2, 2, 1, 1, 2},  //
          {2, 1, 1, 2, 2, 1},  //
          {2, 1, 1, 2, 1, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 1, 1, 1, 2, 1},  //
          {1, 1, 1, 2, 1, 2},  //
          {2, 2, 1, 1, 1, 2},  //
          {1, 1, 2, 1, 2, 1},  //
          {2, 2, 2, 1, 2, 2},  //
          {2, 1, 1, 2, 2, 2},  //
          {1, 2, 1, 2, 1, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 2, 1, 1, 2, 1},  //
          {2, 1, 1, 2, 2, 1},  //
          {1, 2, 1, 2, 1, 2},  //
          {1, 2, 2, 2, 1, 2},  //
          {2, 1, 1, 1, 2, 1},  //
          {1, 2, 2, 2, 1, 1},  //
          {2, 2, 1, 2, 1, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 2, 2, 1, 2, 2},  //
          {1, 1, 1, 2, 1, 2},  //
          {2, 2, 2, 1, 1, 2},  //
          {2, 1, 2, 1, 2, 1},  //
          {1, 1, 2, 1, 2, 2},  //
          {1, 2, 1, 2, 1, 1},  //
          {2, 1, 1, 2, 1, 1}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 1, 2, 2, 2, 1},  //
          {2, 1, 1, 2, 1, 1},  //
          {1, 2, 2, 1, 1, 2},  //
          {1, 1, 2, 1, 2, 2},  //
          {1, 2, 2, 1, 1, 0},  //
          {2, 1, 1, 2, 2, 1},  //
          {2, 1, 1, 2, 1, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{1, 2, 1, 1, 2, 2},  //
          {2, 1, 2, 2, 1, 0},  //
          {1, 2, 1, 1, 2, 1},  //
          {2, 1, 1, 2, 1, 2},  //
          {1, 2, 2, 1, 1, 1},  //
          {2, 1, 2, 1, 1, 2},  //
          {2, 2, 1, 1, 2, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);

  arr = {{{2, 1, 1, 1, 2, 1},  //
          {1, 1, 1, 2, 1, 2},  //
          {2, 2, 1, 1, 1, 2},  //
          {1, 1, 2, 1, 2, 1},  //
          {2, 2, 2, 1, 2, 2},  //
          {2, 1, 1, 2, 2, 0},  //
          {1, 2, 1, 2, 1, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
}

TEST_F(BoardTest, toArray2) {
  using B = BitBully::Board;
  B b;
  B::TBoardArray arr;

  /* Generated by: genSetBoard */
  arr = {{{2, 1, 2, 2, 2, 1},  //
          {2, 1, 1, 2, 1, 1},  //
          {1, 2, 2, 1, 1, 2},  //
          {1, 1, 2, 1, 2, 2},  //
          {1, 2, 2, 1, 1, 0},  //
          {2, 1, 1, 2, 2, 1},  //
          {2, 1, 1, 2, 1, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 1);
  arr = {{{1, 2, 1, 1, 2, 2},  //
          {2, 1, 2, 2, 1, 0},  //
          {1, 2, 1, 1, 2, 1},  //
          {2, 1, 1, 2, 1, 2},  //
          {1, 2, 2, 1, 1, 1},  //
          {2, 1, 2, 1, 1, 2},  //
          {2, 2, 1, 1, 2, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 1);
  arr = {{{2, 1, 1, 1, 2, 1},  //
          {1, 1, 1, 2, 1, 2},  //
          {2, 2, 1, 1, 1, 2},  //
          {1, 1, 2, 1, 2, 1},  //
          {2, 2, 2, 1, 2, 2},  //
          {2, 1, 1, 2, 2, 0},  //
          {1, 2, 1, 2, 1, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 1);

  arr = {{{2, 1, 2, 2, 2, 1},  //
          {2, 1, 1, 2, 1, 1},  //
          {1, 2, 2, 1, 1, 2},  //
          {1, 1, 2, 1, 2, 2},  //
          {1, 2, 2, 1, 1, 2},  //
          {2, 1, 1, 2, 2, 1},  //
          {2, 1, 1, 2, 1, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 0);
  arr = {{{2, 1, 1, 1, 2, 1},  //
          {1, 1, 1, 2, 1, 2},  //
          {2, 2, 1, 1, 1, 2},  //
          {1, 1, 2, 1, 2, 1},  //
          {2, 2, 2, 1, 2, 2},  //
          {2, 1, 1, 2, 2, 2},  //
          {1, 2, 1, 2, 1, 2}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 0);

  arr = {{{2, 2, 1, 2, 1, 0},  //
          {1, 2, 2, 1, 2, 1},  //
          {1, 1, 2, 2, 2, 1},  //
          {1, 2, 0, 0, 0, 0},  //
          {2, 1, 1, 0, 0, 0},  //
          {2, 1, 2, 2, 1, 0},  //
          {1, 1, 2, 1, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 11);
  arr = {{{2, 1, 1, 2, 0, 0},  //
          {1, 1, 2, 2, 0, 0},  //
          {2, 1, 2, 2, 1, 1},  //
          {1, 2, 0, 0, 0, 0},  //
          {1, 2, 1, 0, 0, 0},  //
          {1, 1, 2, 2, 1, 2},  //
          {2, 2, 1, 1, 2, 1}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 11);
  arr = {{{2, 2, 1, 1, 0, 0},  //
          {1, 2, 1, 2, 2, 1},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 2, 0, 0, 0, 0},  //
          {1, 1, 2, 2, 1, 2},  //
          {2, 2, 1, 1, 2, 2},  //
          {1, 1, 1, 2, 1, 1}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 11);
  arr = {{{1, 1, 1, 2, 0, 0},  //
          {1, 2, 1, 2, 0, 0},  //
          {1, 2, 2, 1, 0, 0},  //
          {2, 1, 2, 1, 2, 1},  //
          {1, 1, 1, 2, 1, 0},  //
          {2, 2, 0, 0, 0, 0},  //
          {2, 2, 2, 1, 2, 1}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 11);
  arr = {{{2, 1, 2, 2, 1, 1},  //
          {2, 2, 1, 0, 0, 0},  //
          {2, 1, 2, 0, 0, 0},  //
          {1, 2, 1, 1, 0, 0},  //
          {1, 2, 1, 2, 1, 1},  //
          {1, 2, 1, 2, 1, 0},  //
          {2, 1, 2, 2, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 11);

  arr = {{{2, 2, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 2, 2, 0, 0, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {1, 1, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 30);
  arr = {{{2, 2, 0, 0, 0, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {1, 2, 2, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {1, 1, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 30);
  arr = {{{2, 2, 1, 2, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {1, 2, 1, 0, 0, 0},  //
          {2, 1, 2, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 30);
  arr = {{{1, 2, 1, 0, 0, 0},  //
          {1, 2, 2, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {1, 2, 2, 0, 0, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 30);

  /* Generated by: genSetBoard */
  arr = {{{0, 0, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 41);
  arr = {{{0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 41);
  arr = {{{0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 41);

  arr = {{{0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 42);

  arr = {{{1, 1, 0, 0, 0, 0},  //
          {2, 2, 1, 0, 0, 0},  //
          {2, 1, 2, 2, 1, 1},  //
          {1, 2, 1, 2, 2, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {1, 1, 2, 2, 1, 0},  //
          {2, 2, 2, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 16);
  arr = {{{1, 0, 0, 0, 0, 0},  //
          {2, 1, 1, 0, 0, 0},  //
          {2, 1, 0, 0, 0, 0},  //
          {1, 2, 0, 0, 0, 0},  //
          {1, 2, 1, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 29);
  arr = {{{1, 1, 2, 2, 2, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {2, 2, 1, 1, 0, 0},  //
          {2, 2, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 26);
  arr = {{{2, 2, 1, 2, 0, 0},  //
          {1, 1, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {1, 2, 0, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 1, 2, 1, 2, 1}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 25);
  arr = {{{2, 1, 1, 0, 0, 0},  //
          {1, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {2, 1, 0, 0, 0, 0},  //
          {1, 2, 2, 1, 1, 0},  //
          {2, 1, 2, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0}}};
  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 26);
}

TEST_F(BoardTest, toHuffman) {
  using B = BitBully::Board;
  B b;

  // Board with 12 tokens
  B::TBoardArray arr = {{{0, 0, 0, 0, 0, 0},  //
                         {2, 1, 2, 1, 0, 0},  //
                         {0, 0, 0, 0, 0, 0},  //
                         {1, 2, 1, 2, 1, 0},  //
                         {0, 0, 0, 0, 0, 0},  //
                         {2, 1, 2, 0, 0, 0},  //
                         {0, 0, 0, 0, 0, 0}}};

  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 30);
  ASSERT_EQ(b.toHuffman(), 1998025176);

  // Board with 8 tokens
  arr = {{{1, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {2, 1, 2, 1, 2, 1},  //
          {0, 0, 0, 0, 0, 0},  //
          {2, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0}}};

  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 34);
  ASSERT_EQ(b.toHuffman(), 8877848);

  // Board with 12 tokens
  arr = {{{1, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {1, 1, 1, 2, 1, 0},  //
          {2, 2, 1, 2, 2, 2}}};

  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 30);
  ASSERT_EQ(b.toHuffman(), -2124988676);

  // Board with 11 tokens (non-supported position)
  arr = {{{1, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {0, 0, 0, 0, 0, 0},  //
          {1, 1, 1, 2, 1, 0},  //
          {2, 2, 1, 2, 2, 0}}};

  ASSERT_TRUE(b.setBoard(arr));
  ASSERT_EQ(b.toArray(), arr);
  ASSERT_EQ(b.movesLeft(), 31);
  ASSERT_EQ(b.toHuffman(), 0);
}

TEST_F(BoardTest, allPositions) {
  // https://oeis.org/A212693
  const BitBully::Board b;  // empty board

  const auto expected = {1,    7,     49,    238,    1120,
                         4263, 16422, 54859, 184275, 558186};

  std::vector<long> expectedCumsum(expected.size());

  std::partial_sum(expected.begin(), expected.end(), expectedCumsum.begin());

  int nPly = 0;
  for (auto exp : expected) {
    ASSERT_EQ(b.allPositions(nPly++, true).size(), exp);
  }

  nPly = 0;
  for (auto exp : expectedCumsum) {
    ASSERT_EQ(b.allPositions(nPly++, false).size(), exp);
  }
}

TEST_F(BoardTest, LegalMoves) {
  BitBully::Board b;  // empty board

  auto expectLegalMoves = [&](const std::initializer_list<int> cols) {
    EXPECT_THAT(b.legalMoves(false, false), UnorderedElementsAreArray(cols));
  };

  // Empty board: all columns are legal.
  expectLegalMoves({0, 1, 2, 3, 4, 5, 6});

  // Play one token in each column – all columns are still legal.
  ASSERT_TRUE(b.play("0123456"));
  expectLegalMoves({0, 1, 2, 3, 4, 5, 6});

  // Fill the center column (3). It should no longer be legal.
  ASSERT_TRUE(b.play("33333"));  // now column 3 is full
  expectLegalMoves({0, 1, 2, 4, 5, 6});

  // Fill the left-most column (0). It should no longer be legal.
  ASSERT_TRUE(b.play("00000"));  // now column 0 is full
  expectLegalMoves({1, 2, 4, 5, 6});

  // Fill the right-most column (6). It should no longer be legal.
  ASSERT_TRUE(b.play("66666"));  // now column 6 is full
  expectLegalMoves({1, 2, 4, 5});
}

TEST_F(BoardTest, LegalMoves_nonLosing) {
  BitBully::Board b;  // empty board

  auto expectLegalMoves = [&](const std::initializer_list<int> cols) {
    EXPECT_THAT(b.legalMoves(true, false), UnorderedElementsAreArray(cols));
  };

  // Empty board: all columns are legal.
  expectLegalMoves({0, 1, 2, 3, 4, 5, 6});

  // Play one token in each column – all columns are still legal.
  ASSERT_TRUE(b.play("0123456"));
  expectLegalMoves({0, 1, 2, 3, 4, 5, 6});

  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  O  _  _  _
  // _  _  X  O  _  _  _
  // X  O  X  O  X  O  X
  b = BitBully::Board();
  ASSERT_TRUE(b.play("0123456323"));
  expectLegalMoves({3});

  // Column 2 is a losing move for player X (yellow):
  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  X  _  _  _
  // _  _  _  O  _  _  _
  // _  _  X  O  O  _  _
  // X  O  X  O  X  O  X
  ASSERT_TRUE(b.setBoard("012345632334"));
  expectLegalMoves({0, 1, 3, 4, 5, 6});

  // Columns 1 & 5 are losing columns for 1 (yellow)
  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  X  _  _  _
  // _  _  O  O  O  _  _
  // _  _  X  O  X  _  _
  // X  O  X  O  X  O  X
  ASSERT_TRUE(b.setBoard("01234563233244"));
  expectLegalMoves({0, 2, 3, 4, 6});

  // Yellow has only one legal move:
  // _  _  _  _  _  _  _
  // _  _  _  X  _  _  _
  // _  _  _  X  _  _  _
  // O  _  O  O  O  X  _
  // X  O  X  O  X  O  _
  // X  O  X  O  X  O  X
  ASSERT_TRUE(b.setBoard("01234563233244003551"));
  expectLegalMoves({1});

  // _  _  _  _  _  _  _
  // _  _  _  X  _  _  _
  // _  X  O  X  _  _  _
  // O  X  O  O  O  X  _
  // X  O  X  O  X  O  _
  // X  O  X  O  X  O  X
  ASSERT_TRUE(b.setBoard("01234563233244003551121"));
  expectLegalMoves({0, 1, 2, 3, 4, 5, 6});

  // _  _  _  O  _  _  _
  // _  _  _  X  _  _  _
  // _  X  O  X  _  O  _
  // O  X  O  O  O  X  X
  // X  O  X  O  X  O  X
  // X  O  X  O  X  O  X
  ASSERT_TRUE(b.setBoard("012345632332440035511213656"));
  expectLegalMoves({});

  // Red only has one winning move, all others are immediate losses:
  // _  _  _  O  _  _  _
  // _  _  X  X  X  _  _
  // _  X  O  X  O  O  O
  // O  X  O  O  O  X  X
  // X  O  X  O  X  O  X
  // X  O  X  O  X  O  X
  ASSERT_TRUE(b.setBoard("0123456323324400355112136566244"));
  // expectLegalMoves({6});

  // Red only has one winning move, and a move to neutralize the opponents
  // threat:
  // _  _  X  O  _  _  _
  // _  _  X  X  X  O  _
  // _  X  O  X  O  O  O
  // O  X  O  O  O  X  X
  // X  O  X  O  X  O  X
  // X  O  X  O  X  O  X
  ASSERT_TRUE(b.setBoard("012345632332440035511213656624452"));
  expectLegalMoves({1, 6});

  //
  // _  _  X  O  _  _  _
  // _  O  X  X  X  O  X
  // _  X  O  X  O  O  O
  // O  X  O  O  O  X  X
  // X  O  X  O  X  O  X
  // X  O  X  O  X  O  X
  ASSERT_TRUE(b.setBoard("01234563233244003551121365662445216"));
  expectLegalMoves({0, 1, 4, 5, 6});

  //
  // _  _  X  O  O  X  X
  // _  O  X  X  X  O  X
  // O  X  O  X  O  O  O
  // O  X  O  O  O  X  X
  // X  O  X  O  X  O  X
  // X  O  X  O  X  O  X
  ASSERT_TRUE(b.setBoard("012345632332440035511213656624452164605"));
  expectLegalMoves({0, 1});

  //
  // _  O  X  O  O  X  X
  // _  O  X  X  X  O  X
  // O  X  O  X  O  O  O
  // O  X  O  O  O  X  X
  // X  O  X  O  X  O  X
  // X  O  X  O  X  O  X
  ASSERT_TRUE(b.setBoard("0123456323324400355112136566244521646051"));
  expectLegalMoves({});

  // Another position:
  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  _  _  X  _
  // O  O  _  O  X  X  _
  ASSERT_TRUE(b.setBoard("505143"));
  expectLegalMoves({2});

  //
  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  _  _  O  _
  // _  _  _  X  X  X  O
  ASSERT_TRUE(b.setBoard("36554"));
  expectLegalMoves({2});
}

TEST_F(BoardTest, LegalMoves_orderMoves) {
  BitBully::Board b;  // empty board
  // The order is important now:
  EXPECT_THAT(b.legalMoves(false, true), ElementsAre(3, 2, 4, 1, 5, 0, 6));

  // _  _  _  _  _  _  _
  // _  _  _  _  _  _  _
  // _  _  _  O  _  _  _
  // _  _  X  X  _  _  _
  // _  _  O  X  O  _  _
  // _  _  X  X  O  _  _
  ASSERT_TRUE(b.setBoard("342234332"));
  EXPECT_THAT(b.legalMoves(false, true), ElementsAre(4, 2, 3, 1, 5, 0, 6));

  // _  _  _  _  _  _  _
  // _  O  _  _  _  _  _
  // _  X  _  _  _  _  _
  // _  X  X  _  _  _  _
  // O  X  O  _  _  _  _
  // X  O  O  X  O  _  _
  ASSERT_TRUE(b.setBoard("011212201134"));
  EXPECT_THAT(b.legalMoves(false, true), ElementsAre(3, 0, 2, 4, 1, 5, 6));
}

TEST_F(BoardTest, LegalMoves2) {
  std::mt19937 gen(12345);  // fixed seed, so that a failure can be reproduced

  constexpr int nGames = 2000;
  for (int i = 0; i < nGames; ++i) {
    auto b = BitBully::Board();

    while (!b.hasWin()) {
      // Collect legal moves
      std::vector<int> moves;
      std::vector<int> movesNonLosing;
      for (int c = 0; c < BitBully::Board::N_COLUMNS; c++) {
        if (b.isLegalMove(c)) {
          moves.emplace_back(c);
        } else {
          continue;
        }
        if (auto bb = b.playMoveOnCopy(c); !bb.canWin() || b.canWin(c)) {
          movesNonLosing.emplace_back(c);
        }
      }

      EXPECT_THAT(b.legalMoves(false, false), UnorderedElementsAreArray(moves));
      EXPECT_THAT(b.legalMoves(false, true), UnorderedElementsAreArray(moves));
      ASSERT_THAT(b.legalMoves(true, false),
                  UnorderedElementsAreArray(movesNonLosing));
      ASSERT_THAT(b.legalMoves(true, true),
                  UnorderedElementsAreArray(movesNonLosing));

      if (moves.empty()) break;  // no legal moves -> game finished

      std::uniform_int_distribution<std::size_t> dist(0, moves.size() - 1);
      const int random_move = moves[dist(gen)];

      b.play(random_move);
    }
  }
}

TEST_F(BoardTest, playRejectsMovesAfterWin) {
  using B = BitBully::Board;
  B b;
  ASSERT_TRUE(b.play("0101010"));  // Yellow wins vertically in column 0
  ASSERT_TRUE(b.hasWin());
  const B before = b;

  for (int col = 0; col < B::N_COLUMNS; ++col) {
    EXPECT_TRUE(b.isLegalMove(col));  // only checks the column
    EXPECT_FALSE(b.play(col)) << col;
    EXPECT_FALSE(b.play(std::vector<int>{col})) << col;
    EXPECT_FALSE(b.play(std::to_string(col))) << col;
    EXPECT_EQ(b.playMoveOnCopy(col), B()) << col;  // illegal: empty board
  }
  EXPECT_EQ(b, before);
  EXPECT_TRUE(b.legalMoves(false, false).empty());
  EXPECT_TRUE(b.legalMoves(true, true).empty());

  // A sequence that runs past a win is rejected as a whole.
  B c;
  EXPECT_FALSE(c.play("01010101"));
  EXPECT_FALSE(c.setBoard("01010101"));
  EXPECT_EQ(c, B());
}

TEST_F(BoardTest, getColumnHeight) {
  BitBully::Board b;  // empty board

  for (int col = 0; col < BitBully::Board::N_COLUMNS; ++col) {
    EXPECT_EQ(b.getColumnHeight(col), 0);
  }

  ASSERT_TRUE(b.play("01234560123456"));  // two per column, no win

  for (int col = 0; col < BitBully::Board::N_COLUMNS; ++col) {
    EXPECT_EQ(b.getColumnHeight(col), 2);
  }

  ASSERT_TRUE(b.play("555666"));
  for (int col = 0; col < BitBully::Board::N_COLUMNS; ++col) {
    if (col >= 5 && col <= 6) {
      EXPECT_EQ(b.getColumnHeight(col), 5);
    } else {
      EXPECT_EQ(b.getColumnHeight(col), 2);
    }
  }

  ASSERT_TRUE(b.play("65"));
  EXPECT_EQ(b.getColumnHeight(5), 6);
  EXPECT_EQ(b.getColumnHeight(6), 6);
}
