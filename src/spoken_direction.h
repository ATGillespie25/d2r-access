#pragma once

#include "direction_frame.h"
#include "speech_strings.h"

// How every direction is said, always in the frame of direction_frame.h: as the arrow
// key or pair of keys that walks that way, as a compass point (north is up), or as a
// clock hour (twelve is up). docs/speech-design.md#spoken-directions
namespace D2RAccess::SpokenDirection {
// Saved by number (`direction-style`): append, never reorder.
enum class Style { Compass, Clock, Arrows, Count };
Style CurrentStyle();
void SetStyle(Style style);

// What a world offset is said as: the nearest of the eight ways the arrows walk,
// clockwise from up, or one of the twelve hours, 0 being twelve.
int Bucket(CollisionWorld::Position offset, Style style);
// A world offset as it is said now.
const char* Of(CollisionWorld::Position offset, const Strings::Table& strings);
}
