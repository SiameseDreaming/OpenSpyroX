#pragma once
// A normal boot and Quick Start B enter the same persistent game.
// Tests and level fixtures must never write the player's profile.
static inline int testing_session(unsigned cinema,unsigned actions,unsigned level,unsigned tour,
                             unsigned sweep,unsigned benchmark,unsigned stress,unsigned viewer){
    return cinema || actions || level || tour || sweep || benchmark || stress || viewer;
}
