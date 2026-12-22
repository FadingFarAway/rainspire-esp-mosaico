#pragma once
#include <stdint.h>
#include "art/lighting.h"
namespace spire::terrace {
struct Point { int x,y; };
// World units are squares. The near edge of each cell is y + .5.
Point project(float x,float y,float z=0);
void begin(float playerX,float playerY);
void deck();
void object(int x,int y);
void gate(int x,int y,int kind,int age);
void radiance();
actors::KeyLight cast(int x,int y,int r);
int parallaxX();
int parallaxY();
}
