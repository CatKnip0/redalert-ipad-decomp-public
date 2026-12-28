#ifndef ZERO_H
#define ZERO_H
struct ConstVector { fixed x, y, z; };                                  // no constructor, so the compiler knows that a constant one never changes
extern const ConstVector ZERO_PLAIN;                                    // ZERO
#endif
