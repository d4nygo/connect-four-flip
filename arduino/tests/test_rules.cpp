// Tests for rules.h, run on a computer:  see README.md in this folder.
#include "check.h"
#include "../connect_four_flip/rules.h"
#include <cstring>

// Build a board from a picture, TOP row first: '.' empty, 'R' red, 'Y' yellow.
static void fromPicture(Board b, const char* rows[6]) {
  for (int i = 0; i < 6; i++)
    for (int c = 0; c < 7; c++) {
      char ch = rows[i][c];
      b[5 - i][c] = ch == 'R' ? RED : ch == 'Y' ? YELLOW : EMPTY;
    }
}

// Places the picture, then removes the coin at (row,col) and drops it back,
// so the pattern check sees it as "the coin just dropped".
static bool madeBy(const char* rows[6], int row, int col, int pattern) {
  Board b; fromPicture(b, rows);
  return patternMade(b, row, col, pattern);
}

int main() {
  Board b;
  // --- gravity and full column
  clearBoard(b);
  CHECK(dropCoin(b, 3, RED) == 0);
  CHECK(dropCoin(b, 3, YELLOW) == 1);
  for (int i = 2; i < 6; i++) dropCoin(b, 3, RED);
  CHECK(dropCoin(b, 3, RED) == -1);
  CHECK(dropCoin(b, 7, RED) == -1);
  CHECK(!isFull(b));
  CHECK(otherPlayer(RED) == YELLOW && otherPlayer(YELLOW) == RED);

  // --- normal wins in all 4 directions
  { const char* p[6] = {".......",".......",".......",".......",".......","RRRR..."};
    fromPicture(b, p); CHECK(makesLine(b, 0, 3)); CHECK(makesLine(b, 0, 0)); }
  { const char* p[6] = {".......",".......","R......","R......","R......","R......"};
    fromPicture(b, p); CHECK(makesLine(b, 3, 0)); }
  { const char* p[6] = {".......",".......","...Y...","..YR...",".YRR...","YRRR..."};
    fromPicture(b, p); CHECK(makesLine(b, 3, 3)); CHECK(hasAnyLine(b, YELLOW)); CHECK(!hasAnyLine(b, RED)); }
  { const char* p[6] = {".......",".......","R......","YR.....","YYR....","YYYR..."};
    fromPicture(b, p); CHECK(makesLine(b, 0, 3)); CHECK(hasAnyLine(b, RED)); }
  { const char* p[6] = {".......",".......",".......",".......",".......","RRR.RRR"};
    fromPicture(b, p); CHECK(!makesLine(b, 0, 2)); CHECK(!hasAnyLine(b, RED)); }
  { const char* p[6] = {".......",".......",".......",".......",".......","RRRRR.."};
    fromPicture(b, p); CHECK(makesLine(b, 0, 4)); }   // 5 in a row also wins

  // --- full board
  { const char* p[6] = {"RYRYRYR","RYRYRYR","YRYRYRY","YRYRYRY","RYRYRYR","RYRYRYR"};
    fromPicture(b, p); CHECK(isFull(b)); }

  // --- patterns as drawn, the new coin can be any of the 4
  const char* box[6]    = {".......",".......",".......",".......","RR.....","RR....."};
  const char* tee[6]    = {".......",".......",".......",".......","RRR....",".R....."};
  const char* ell[6]    = {".......",".......",".......","R......","R......","RR....."};
  const char* flatL[6]  = {".......",".......",".......",".......","R......","RRR...."};
  const char* zig[6]    = {".......",".......",".......",".......",".RR....","RR....."};
  CHECK(madeBy(box, 0, 0, 0)); CHECK(madeBy(box, 1, 1, 0));
  CHECK(madeBy(tee, 1, 0, 1)); CHECK(madeBy(tee, 0, 1, 1)); CHECK(madeBy(tee, 1, 2, 1));
  CHECK(madeBy(ell, 2, 0, 2)); CHECK(madeBy(ell, 0, 1, 2));
  CHECK(madeBy(flatL, 1, 0, 3)); CHECK(madeBy(flatL, 0, 2, 3));
  CHECK(madeBy(zig, 1, 2, 4)); CHECK(madeBy(zig, 0, 0, 4));
  // wrong pattern chosen -> no
  CHECK(!madeBy(box, 0, 0, 1)); CHECK(!madeBy(tee, 1, 1, 0));
  // left-right mirrors count
  const char* ellM[6]   = {".......",".......",".......",".R.....",".R.....","RR....."};
  const char* flatLM[6] = {".......",".......",".......",".......","..R....","RRR...."};
  const char* zigM[6]   = {".......",".......",".......",".......","RR.....",".RR...."};
  CHECK(madeBy(ellM, 0, 0, 2)); CHECK(madeBy(flatLM, 1, 2, 3)); CHECK(madeBy(zigM, 1, 0, 4));
  // turned or upside down do NOT count
  const char* teeUp[6]  = {".......",".......",".......",".......",".R.....","RRR...."};
  const char* ellUp[6]  = {".......",".......",".......","RR.....","R......","R......"};
  const char* zigTurn[6]= {".......",".......",".......","R......","RR.....",".R....."};
  CHECK(!madeBy(teeUp, 1, 1, 1)); CHECK(!madeBy(teeUp, 0, 0, 1));
  CHECK(!madeBy(ellUp, 2, 1, 2)); CHECK(!madeBy(ellUp, 0, 0, 2));
  CHECK(!madeBy(zigTurn, 2, 0, 4));
  // one wrong colour coin in the shape -> no; yellow's own box -> yes
  const char* mixed[6]  = {".......",".......",".......",".......","RY.....","RR....."};
  CHECK(!madeBy(mixed, 1, 0, 0));
  const char* yBox[6]   = {".......",".......",".......",".......",".YY....",".YY...."};
  CHECK(madeBy(yBox, 1, 2, 0));
  // pattern must include the new coin: box elsewhere, new coin outside it
  const char* boxFar[6] = {".......",".......",".......",".......","RR.....","RR...R."};
  CHECK(!madeBy(boxFar, 0, 5, 0));
  // a straight line is never a pattern
  const char* line4[6]  = {".......",".......",".......",".......",".......","RRRR..."};
  for (int p = 0; p < 5; p++) CHECK(!madeBy(line4, 0, 3, p));
  // shape at the right edge, mirrored, high up
  const char* edge[6]   = {"....RRR",".....R.",".......",".......",".......","......."};
  CHECK(madeBy(edge, 5, 6, 1));

  // --- the flip example from docs/02-game-rules.md
  { const char* before[6] = {".......",".......",".......","RRR....","YYYR...","YYRY..."};
    const char* after[6]  = {".......",".......",".......","YYR....","YYYY...","RRRR..."};
    Board a, want; fromPicture(a, before); fromPicture(want, after);
    CHECK(!hasAnyLine(a, RED) && !hasAnyLine(a, YELLOW));
    flipBoard(a);
    CHECK(std::memcmp(a, want, sizeof(Board)) == 0);
    CHECK(hasAnyLine(a, RED) && hasAnyLine(a, YELLOW)); }
  // flipping twice gives the original back; full column reverses fully
  { const char* p[6] = {"R......","Y......","Y......","R......","R..Y...","Y..RRY."};
    Board a, orig; fromPicture(a, p); fromPicture(orig, p);
    flipBoard(a); CHECK(a[0][0] == RED && a[5][0] == YELLOW && a[0][5] == YELLOW);
    flipBoard(a); CHECK(std::memcmp(a, orig, sizeof(Board)) == 0); }

  // --- text for ProtoPie: top row first
  { const char* p[6] = {"R......",".......",".......",".......",".......","......Y"};
    fromPicture(b, p); char t[43]; boardToText(b, t);
    CHECK(std::strlen(t) == 42); CHECK(t[0] == '1'); CHECK(t[41] == '2');
    CHECK(holeNumber(5, 0) == 0); CHECK(holeNumber(0, 6) == 41); CHECK(holeNumber(0, 3) == 38); }

  return finish("rules");
}
