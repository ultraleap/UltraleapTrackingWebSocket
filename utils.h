#pragma once

#include <LeapC.h>

#include <array>
#include <string>

// Maximum payload size for the main tracking frame
constexpr size_t LEAP_FRAME_MAX_SIZE = 12544; // Calculated from original internal sizes

int leapFrameToJSON(const LEAP_TRACKING_EVENT *frame, char *buf);

const char *leapResultToString(eLeapRS result);
