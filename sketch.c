// Basic program skeleton for a Sketch File (.sk) Viewer
#include "displayfull.h"
#include "sketch.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// Allocate memory for a drawing state and initialise it
state *newState() {
  state *s = malloc(sizeof(state));
  s->x = 0;
  s->y = 0;
  s->tx = 0;
  s->ty = 0;
  s->tool = LINE;
  s->start = 0;
  s->data = 0;
  s->end = false;
  return s;
}

// Release all memory associated with the drawing state
void freeState(state *s) {
  free(s);
}

// Extract an opcode from a byte (two most significant bits).
int getOpcode(byte b) {
  int opcode = 0;
  if ((b >> 6) == 2) opcode = 2;
  else if ((b >> 6) == 1) opcode = 1;
  else if ((b >> 6) == 0) opcode = 0;
  else opcode = 3;
  return opcode;
}

// Extract an operand (-32..31) from the rightmost 6 bits of a byte.
int getOperand(byte b) {
  int operand = b & 63;
  if (operand & 32) operand -= 64;
  return operand;
}

void dy(display *d, state *s, int operand) {
  s->ty += operand;
  if (s->tool == LINE) line(d, s->x, s->y, s->tx, s->ty);
  else if (s->tool == BLOCK) block(d, s->x, s->y, s->tx - s->x, s->ty - s->y);
  s->x = s->tx;
  s->y = s->ty;
}

void tool(display *d, state *s, int operand) {
  switch(operand) {
    case NONE:
      s->tool = operand;
      break;
    case LINE:
      s->tool = operand;
      break;
    case BLOCK:
      s->tool = operand;
      break;
    case COLOUR:
      colour(d, s->data);
      break;
    case TARGETX:
      s->tx = s->data;
      break;
    case TARGETY:
      s->ty = s->data;
      break;
    case SHOW:
      show(d);
      break;
    case PAUSE:
      pause(d, s->data);
      break;
    case NEXTFRAME:
      s->end = true;
      show(d);
  }

  s->data = 0;
}

// Execute the next byte of the command sequence.
void obey(display *d, state *s, byte op) {
  int opcode = getOpcode(op);
  int operand = getOperand(op);

  printf("op is (x) %x,  code is (d) %d, operand is (x) %x\n", op, opcode, operand);

  switch(opcode) {
    case DX:
      s->tx += operand;
      break;
    case DY:
      dy(d, s, operand);
      break;
    case TOOL:
      tool(d, s, operand);
      break;
    case DATA:
      printf("data was (x) %x", s->data);
      s->data = s->data << 6;
      s->data = s->data | (operand & 63);
      printf(" and is now (x) %x\n", s->data);
  }
}

// Draw a frame of the sketch file. For basic and intermediate sketch files
// this means drawing the full sketch whenever this function is called.
// For advanced sketch files this means drawing the current frame whenever
// this function is called.
bool processSketch(display *d, const char pressedKey, void *data) {
  state *s = (state*) data;
  
  if (data == NULL) return (pressedKey == 27);

  char *filename = getName(d);
  FILE *sketch = fopen(filename, "rb");

  printf("\n----------\n%s\n----------\n", getName(d));

  if (s->end) {
    fseek(sketch, s->start, 0);
    s->end = false;
  }

  while (!feof(sketch)) {
    byte b = fgetc(sketch);
    s->start++;
    obey(d, s, b);
    if ((getOpcode(b) == TOOL) && (getOperand(b) == NEXTFRAME)) {
      s->x = 0;
      s->y = 0;
      return (pressedKey == 27);
    }
  }

  show(d);
  fclose(sketch);
  
  s->x = 0;
  s->y = 0;
  s->tx = 0;
  s->ty = 0;
  s->start = 0;
  s->data = 0;
  s->tool = LINE;

  return (pressedKey == 27);
}

// View a sketch file in a 200x200 pixel window given the filename
void view(char *filename) {
  display *d = newDisplay(filename, 200, 200);
  state *s = newState();
  run(d, s, processSketch);
  freeState(s);
  freeDisplay(d);
}

// Include a main function only if we are not testing (make sketch),
// otherwise use the main function of the test.c file (make test).
#ifndef TESTING
int main(int n, char *args[n]) {
  if (n != 2) { // return usage hint if not exactly one argument
    printf("Use ./sketch file\n");
    exit(1);
  } else view(args[1]); // otherwise view sketch file in argument
  return 0;
}
#endif
