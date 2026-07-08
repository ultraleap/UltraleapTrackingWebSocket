#pragma once

#include <LeapC.h>

#include <array>
#include <string>

constexpr size_t LEAP_FINGER_MAX_SIZE = 1024;
constexpr size_t LEAP_HAND_POINTABLES_MAX_SIZE = 5 * LEAP_FINGER_MAX_SIZE;
constexpr size_t LEAP_POINTABLES_MAX_SIZE = 2 * LEAP_HAND_POINTABLES_MAX_SIZE;

constexpr size_t LEAP_HAND_MAX_SIZE = 1024;
constexpr size_t LEAP_HANDS_MAX_SIZE = 2 * LEAP_HAND_MAX_SIZE;

constexpr size_t LEAP_FRAME_MAX_SIZE =
    LEAP_POINTABLES_MAX_SIZE + LEAP_HANDS_MAX_SIZE + 256;

constexpr size_t JSON_LIST_FORMAT_SIZE = 8;

int leapHandsToJSON(char *buf, LEAP_HAND *hands, int count);
int leapFrameToJSON(const LEAP_TRACKING_EVENT *frame, LEAP_HAND *hands,
                    char *buf);
int leapHandsToPointablesJSON(char *buf, LEAP_HAND *hands, int count);
int leapHandToJSON(char *buf, LEAP_HAND hand);
int leapHandToPointablesJSON(char *buf, LEAP_HAND hand);
int leapFingerToPointableJSON(char *buf, LEAP_DIGIT finger, uint32_t handId,
                              int type);

std::array<float, 9> quaternionToMatrix(const std::array<float, 4> &quaternion);
std::array<float, 9> leapQuaternionToMatrix(LEAP_QUATERNION quaternion);
std::array<float, 3> getBoneDirection(LEAP_BONE bone);
std::array<float, 3> getFingerDirection(LEAP_BONE tip, LEAP_BONE base);
std::array<float, 9> getBoneBasis(LEAP_VECTOR prevJoint,
                                  LEAP_QUATERNION rotation);

float getLeapQuaternionMagnitudeSquared(LEAP_QUATERNION quaternion);
float getMagnitude(const std::array<float, 3> &vector);

int createJSONListFormat(char *buf, int count);

int setBit(int data, int row);
int clearBit(int data, int row);
bool isBitSet(int data, int row);

float getAvgPointableWidth(LEAP_DIGIT finger);

const char *ultraleapResultToCharArray(eLeapRS result);

enum FLAGS { NEW, FOCUSED, BACKGROUND };
