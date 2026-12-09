// =====================================================================
//  rules.h  ·  Connect Four Flip: the game rules, and nothing else
// =====================================================================
//  This file knows nothing about sensors, motors or ProtoPie. It only
//  knows the board and the rules from docs/02-game-rules.md.
//  Because it needs no hardware, it is tested on a normal computer
//  (see arduino/tests/). If you change a rule, change it here, update
//  docs/02-game-rules.md, and run the tests again.
//
//  The board is a grid of numbers:  board[row][col]
//     row 0 = bottom, row 5 = top      col 0 = left, col 6 = right
//     0 = empty, 1 = red (Player 1), 2 = yellow (Player 2)
// =====================================================================
#pragma once

const int ROWS = 6;
const int COLS = 7;

const int EMPTY  = 0;
const int RED    = 1;   // Player 1, always starts
const int YELLOW = 2;   // Player 2

const int PATTERN_COUNT = 5;   // 0 box, 1 T, 2 L, 3 flat L, 4 zigzag

typedef int Board[ROWS][COLS];

// The other player: 1 -> 2, 2 -> 1
inline int otherPlayer(int player) {
  return (player == RED) ? YELLOW : RED;
}

// Empty the whole board.
inline void clearBoard(Board board) {
  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++)
      board[r][c] = EMPTY;
}

// Gravity: put the player's coin in the lowest empty hole of the column.
// Returns the row it landed in, or -1 if the column is full (or wrong).
inline int dropCoin(Board board, int col, int player) {
  if (col < 0 || col >= COLS) return -1;
  for (int r = 0; r < ROWS; r++) {
    if (board[r][col] == EMPTY) {
      board[r][col] = player;
      return r;
    }
  }
  return -1;
}

// True when every hole has a coin.
inline bool isFull(Board board) {
  for (int c = 0; c < COLS; c++)
    if (board[ROWS - 1][c] == EMPTY) return false;
  return true;
}

// Counts coins of the same colour in a straight line through (row, col),
// in one direction (dr, dc) and its opposite. Example: dr=0, dc=1 is
// horizontal. Returns the length of that line (1 = just the coin itself).
inline int countLine(Board board, int row, int col, int dr, int dc) {
  int player = board[row][col];
  if (player == EMPTY) return 0;
  int count = 1;
  // walk forwards
  int r = row + dr, c = col + dc;
  while (r >= 0 && r < ROWS && c >= 0 && c < COLS && board[r][c] == player) {
    count++; r += dr; c += dc;
  }
  // walk backwards
  r = row - dr; c = col - dc;
  while (r >= 0 && r < ROWS && c >= 0 && c < COLS && board[r][c] == player) {
    count++; r -= dr; c -= dc;
  }
  return count;
}

// Normal win check: does the coin at (row, col) make 4 or more in a row?
// Checks horizontal, vertical and both diagonals.
inline bool makesLine(Board board, int row, int col) {
  return countLine(board, row, col, 0, 1) >= 4     // horizontal  -
      || countLine(board, row, col, 1, 0) >= 4     // vertical    |
      || countLine(board, row, col, 1, 1) >= 4     // diagonal    /
      || countLine(board, row, col, 1, -1) >= 4;   // diagonal    '\'
}

// After a flip: does this player have at least one line of 4+ anywhere?
inline bool hasAnyLine(Board board, int player) {
  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++)
      if (board[r][c] == player && makesLine(board, r, c)) return true;
  return false;
}

// ---------------------------------------------------------------------
//  Flip patterns, written exactly as drawn in docs/02-game-rules.md.
//  Each coin is {across, down}: across counts to the right, down counts
//  DOWN from the top of the drawing (like reading a page).
//
//   BOX     T        L      FLAT L    ZIGZAG
//   X X     X X X    X .    X . .     . X X
//   X X     . X .    X .    X X X     X X .
//                    X X
// ---------------------------------------------------------------------
const int PATTERN_CELLS[PATTERN_COUNT][4][2] = {
  { {0,0}, {1,0}, {0,1}, {1,1} },   // 0 BOX
  { {0,0}, {1,0}, {2,0}, {1,1} },   // 1 T
  { {0,0}, {0,1}, {0,2}, {1,2} },   // 2 L
  { {0,0}, {0,1}, {1,1}, {2,1} },   // 3 FLAT L
  { {1,0}, {2,0}, {0,1}, {1,1} },   // 4 ZIGZAG
};

// Pattern check: did the coin just dropped at (row, col) complete the
// chosen pattern in its own colour?
//  - the shape must be as drawn, or its left-right mirror (never turned)
//  - all 4 coins must be the dropping player's colour
//  - the new coin must be one of the 4
// How: try the shape as drawn and mirrored, and try the new coin as each
// of the 4 coins of the shape. If all 4 holes are the player's, it's made.
inline bool patternMade(Board board, int row, int col, int pattern) {
  if (pattern < 0 || pattern >= PATTERN_COUNT) return false;
  int player = board[row][col];
  if (player == EMPTY) return false;

  for (int mirror = 0; mirror < 2; mirror++) {
    int sideways = (mirror == 0) ? 1 : -1;      // -1 flips left and right
    for (int anchor = 0; anchor < 4; anchor++) {   // the new coin is this one
      int anchorAcross = PATTERN_CELLS[pattern][anchor][0];
      int anchorDown   = PATTERN_CELLS[pattern][anchor][1];
      bool allMine = true;
      for (int i = 0; i < 4 && allMine; i++) {
        int across = PATTERN_CELLS[pattern][i][0] - anchorAcross;
        int down   = PATTERN_CELLS[pattern][i][1] - anchorDown;
        int r = row - down;               // "down" in the drawing = lower row
        int c = col + sideways * across;
        if (r < 0 || r >= ROWS || c < 0 || c >= COLS || board[r][c] != player)
          allMine = false;
      }
      if (allMine) return true;
    }
  }
  return false;
}

// The flip: every column keeps its coins, but their order is reversed
// (top coin becomes the bottom coin). Columns never swap.
inline void flipBoard(Board board) {
  for (int c = 0; c < COLS; c++) {
    int coins = 0;                               // how many coins in this column
    while (coins < ROWS && board[coins][c] != EMPTY) coins++;
    for (int i = 0; i < coins / 2; i++) {        // swap ends towards the middle
      int temp = board[i][c];
      board[i][c] = board[coins - 1 - i][c];
      board[coins - 1 - i][c] = temp;
    }
  }
}

// The board as 42 digits for ProtoPie, TOP row first, left to right.
// Digit number k (counting from 0) is the hole at
//   row = 5 - k / 7,  col = k % 7
// "out" must have room for 43 characters (42 digits + end marker).
inline void boardToText(Board board, char out[43]) {
  int k = 0;
  for (int r = ROWS - 1; r >= 0; r--)
    for (int c = 0; c < COLS; c++)
      out[k++] = (char)('0' + board[r][c]);
  out[42] = '\0';
}

// Position of a hole in that 42-digit text (0 = top-left, 41 = bottom-right).
inline int holeNumber(int row, int col) {
  return (ROWS - 1 - row) * COLS + col;
}
