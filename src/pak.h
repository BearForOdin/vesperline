// The one-file Windows download: tools/pack.py appends the game data to the exe, and this reads it back.
#pragma once
#include <string>
namespace pak {
bool open();                 // false when this exe carries no data (a development build)
void start(const std::string&root); // serve reads below this folder and begin unpacking on worker threads
void loaded();               // start-up is over: unpack what is needed later, quietly
std::string report();
}
