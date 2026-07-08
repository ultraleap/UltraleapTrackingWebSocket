#include "utils.h"

#include <LeapC.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <vector>

int leapFrameToJSON(const LEAP_TRACKING_EVENT *frame, LEAP_HAND *hands,
                    char *buf) {
  const char *payload =
      "{"
      "\"currentFrameRate\": %f,"
      "\"devices\": [],"
      "\"id\": %" PRId64
      ","
      "\"timestamp\": %" PRId64
      ","
      "\"hands\": %s,"
      "\"pointables\": %s"
      "}";

  std::vector<char> handBuf(LEAP_HANDS_MAX_SIZE);
  std::vector<char> pointablesBuf(LEAP_POINTABLES_MAX_SIZE);

  leapHandsToJSON(handBuf.data(), frame->pHands, frame->nHands);
  leapHandsToPointablesJSON(pointablesBuf.data(), frame->pHands, frame->nHands);

  int len = snprintf(buf, LEAP_FRAME_MAX_SIZE, payload, frame->framerate,
                     frame->tracking_frame_id, frame->info.timestamp,
                     handBuf.data(), pointablesBuf.data());

  return len;
}

int leapHandsToJSON(char *buf, LEAP_HAND *hands, int count) {
  std::vector<char> payload(JSON_LIST_FORMAT_SIZE);
  int length = createJSONListFormat(payload.data(), count);

  switch (count) {
    case 0:
      length = snprintf(buf, LEAP_HANDS_MAX_SIZE, "%s", payload.data());
      break;
    case 1: {
      std::vector<char> hand(LEAP_HAND_MAX_SIZE);
      leapHandToJSON(hand.data(), hands[0]);
      length = snprintf(buf, LEAP_HANDS_MAX_SIZE, payload.data(), hand.data());
      break;
    }
    case 2: {
      std::vector<char> firstHand(LEAP_HAND_MAX_SIZE);
      std::vector<char> secondHand(LEAP_HAND_MAX_SIZE);
      leapHandToJSON(firstHand.data(), hands[0]);
      leapHandToJSON(secondHand.data(), hands[1]);
      length = snprintf(buf, LEAP_HANDS_MAX_SIZE, payload.data(),
                        firstHand.data(), secondHand.data());
      break;
    }
    default:
      length = snprintf(buf, LEAP_HANDS_MAX_SIZE, "undefined");
      break;
  }

  return length;
}

int leapHandToJSON(char *buf, LEAP_HAND hand) {
  const char *payload =
      "{"
      "\"armBasis\": ["
      "[%f,%f,%f],"
      "[%f,%f,%f],"
      "[%f,%f,%f]"
      "],"
      "\"armWidth\": %f,"
      "\"confidence\": %f,"
      "\"direction\": [%f,%f,%f],"
      "\"elbow\": [%f,%f,%f],"
      "\"grabAngle\": %f,"
      "\"grabStrength\": %f,"
      "\"id\": %" PRIu32
      ","
      "\"palmNormal\": [%f,%f,%f],"
      "\"palmPosition\": [%f,%f,%f],"
      "\"palmVelocity\": [%f,%f,%f],"
      "\"palmWidth\": %f,"
      "\"pinchDistance\": %f,"
      "\"pinchStrength\": %f,"
      "\"timeVisible\": %f,"
      "\"type\": %s,"
      "\"wrist\": [%f,%f,%f]"
      "}";

  std::array<float, 9> mat =
      getBoneBasis(hand.arm.prev_joint, hand.arm.rotation);

  int length = snprintf(
      buf, LEAP_HAND_MAX_SIZE, payload, mat[0], mat[1], mat[2], mat[3], mat[4],
      mat[5], mat[6], mat[7], mat[8], hand.arm.width, hand.confidence,
      hand.palm.direction.x, hand.palm.direction.y, hand.palm.direction.z,
      hand.arm.prev_joint.x, hand.arm.prev_joint.y, hand.arm.prev_joint.z,
      hand.grab_angle, hand.grab_strength, hand.id, hand.palm.normal.x,
      hand.palm.normal.y, hand.palm.normal.z, hand.palm.position.x,
      hand.palm.position.y, hand.palm.position.z, hand.palm.velocity.x,
      hand.palm.velocity.y, hand.palm.velocity.z, hand.palm.width,
      hand.pinch_distance, hand.pinch_strength, hand.visible_time / 1000000.0,
      hand.type == eLeapHandType_Left ? "\"left\"" : "\"right\"",
      hand.arm.next_joint.x, hand.arm.next_joint.y, hand.arm.next_joint.z);

  return length;
}

int leapHandToPointablesJSON(char *buf, LEAP_HAND hand) {
  const char *payload = "%s, %s, %s, %s, %s";

  std::vector<char> thumb(LEAP_FINGER_MAX_SIZE);
  std::vector<char> index(LEAP_FINGER_MAX_SIZE);
  std::vector<char> middle(LEAP_FINGER_MAX_SIZE);
  std::vector<char> ring(LEAP_FINGER_MAX_SIZE);
  std::vector<char> pinky(LEAP_FINGER_MAX_SIZE);

  leapFingerToPointableJSON(thumb.data(), hand.thumb, hand.id, 0);
  leapFingerToPointableJSON(index.data(), hand.index, hand.id, 1);
  leapFingerToPointableJSON(middle.data(), hand.middle, hand.id, 2);
  leapFingerToPointableJSON(ring.data(), hand.ring, hand.id, 3);
  leapFingerToPointableJSON(pinky.data(), hand.pinky, hand.id, 4);

  int length =
      snprintf(buf, LEAP_HAND_POINTABLES_MAX_SIZE, payload, thumb.data(),
               index.data(), middle.data(), ring.data(), pinky.data());

  return length;
}

int leapFingerToPointableJSON(char *buf, LEAP_DIGIT finger, uint32_t handId,
                              int type) {
  const char *payload =
      "{"
      "\"bases\": ["
      "["
      "[%f,%f,%f],"
      "[%f,%f,%f],"
      "[%f,%f,%f]"
      "],"
      "["
      "[%f,%f,%f],"
      "[%f,%f,%f],"
      "[%f,%f,%f]"
      "],"
      "["
      "[%f,%f,%f],"
      "[%f,%f,%f],"
      "[%f,%f,%f]"
      "],"
      "["
      "[%f,%f,%f],"
      "[%f,%f,%f],"
      "[%f,%f,%f]"
      "]"
      "],"
      "\"btipPosition\": [%f,%f,%f],"
      "\"carpPosition\": [%f,%f,%f],"
      "\"dipPosition\": [%f,%f,%f],"
      "\"mcpPosition\": [%f,%f,%f],"
      "\"pipPosition\": [%f,%f,%f],"
      "\"tipPosition\": [%f,%f,%f],"
      "\"direction\": [%f,%f,%f],"
      "\"extended\": %s,"
      "\"handId\": %" PRIu32
      ","
      "\"id\": %" PRId32
      ","
      "\"length\": %f,"
      "\"type\": %d,"
      "\"width\": %f"
      "}";

  std::array<float, 9> mcpMat =
      getBoneBasis(finger.metacarpal.prev_joint, finger.metacarpal.rotation);
  std::array<float, 9> prxMat =
      getBoneBasis(finger.proximal.prev_joint, finger.proximal.rotation);
  std::array<float, 9> mdlMat = getBoneBasis(finger.intermediate.prev_joint,
                                             finger.intermediate.rotation);
  std::array<float, 9> disMat =
      getBoneBasis(finger.distal.prev_joint, finger.distal.rotation);

  std::array<float, 3> direction =
      getFingerDirection(finger.distal, finger.metacarpal);

  float avgWidth = getAvgPointableWidth(finger) / 10.0;

  int length = snprintf(
      buf, LEAP_FINGER_MAX_SIZE, payload, mcpMat[0], mcpMat[1], mcpMat[2],
      mcpMat[3], mcpMat[4], mcpMat[5], mcpMat[6], mcpMat[7], mcpMat[8],

      prxMat[0], prxMat[1], prxMat[2], prxMat[3], prxMat[4], prxMat[5],
      prxMat[6], prxMat[7], prxMat[8],

      mdlMat[0], mdlMat[1], mdlMat[2], mdlMat[3], mdlMat[4], mdlMat[5],
      mdlMat[6], mdlMat[7], mdlMat[8],

      disMat[0], disMat[1], disMat[2], disMat[3], disMat[4], disMat[5],
      disMat[6], disMat[7], disMat[8],

      finger.distal.next_joint.x, finger.distal.next_joint.y,
      finger.distal.next_joint.z,  // Tip
      finger.metacarpal.prev_joint.x, finger.metacarpal.prev_joint.y,
      finger.metacarpal.prev_joint.z,  // Base end of metacarp (closest to
                                       // wrist)
      finger.distal.prev_joint.x, finger.distal.prev_joint.y,
      finger.distal.prev_joint.z,  // Base of distal (closest to intermediate)
      finger.metacarpal.next_joint.x, finger.metacarpal.next_joint.y,
      finger.metacarpal.next_joint.z,  // Between metacarp and proximal
      finger.proximal.next_joint.x, finger.proximal.next_joint.y,
      finger.proximal.next_joint.z,  // Between proximal and intermediate
      finger.distal.next_joint.x, finger.distal.next_joint.y,
      finger.distal.next_joint.z,  // Tip
      direction[0], direction[1], direction[2],
      finger.is_extended ? "true" : "false", handId,
      (handId * 10) + finger.finger_id,
      finger.distal.width,  // Return the width of the distal
      type, avgWidth);

  return length;
}

int leapHandsToPointablesJSON(char *buf, LEAP_HAND *hands, int count) {
  std::vector<char> payload(JSON_LIST_FORMAT_SIZE);
  int length = createJSONListFormat(payload.data(), count);

  switch (count) {
    case 0:
      length = snprintf(buf, LEAP_POINTABLES_MAX_SIZE, "%s", payload.data());
      break;
    case 1: {
      std::vector<char> hand(LEAP_HAND_POINTABLES_MAX_SIZE);
      leapHandToPointablesJSON(hand.data(), hands[0]);
      length =
          snprintf(buf, LEAP_POINTABLES_MAX_SIZE, payload.data(), hand.data());
      break;
    }
    case 2: {
      std::vector<char> firstHand(LEAP_HAND_POINTABLES_MAX_SIZE);
      std::vector<char> secondHand(LEAP_HAND_POINTABLES_MAX_SIZE);
      leapHandToPointablesJSON(firstHand.data(), hands[0]);
      leapHandToPointablesJSON(secondHand.data(), hands[1]);
      length = snprintf(buf, LEAP_POINTABLES_MAX_SIZE, payload.data(),
                        firstHand.data(), secondHand.data());
      break;
    }
    default:
      break;
  }

  return length;
}

int createJSONListFormat(char *buf, int count) {
  const char *payload =
      "["
      "%s"
      "]";

  int length = 4;

  switch (count) {
    case 0:
      length = snprintf(buf, JSON_LIST_FORMAT_SIZE, payload, "");
      break;
    case 1:
      length = snprintf(buf, JSON_LIST_FORMAT_SIZE, payload, "%s");
      break;
    case 2:
      length = snprintf(buf, JSON_LIST_FORMAT_SIZE, payload, "%s,%s");
      break;
    default:
      break;
  }

  return length;
}

// Source: https://www.flipcode.com/documents/matrfaq.html#Q54
std::array<float, 9> quaternionToMatrix(
    const std::array<float, 4> &quaternion) {
  std::array<float, 9> mat;

  float X = quaternion[0];
  float Y = quaternion[1];
  float Z = quaternion[2];
  float W = quaternion[3];

  float xx = X * X;
  float xy = X * Y;
  float xz = X * Z;
  float xw = X * W;

  float yy = Y * Y;
  float yz = Y * Z;
  float yw = Y * W;

  float zz = Z * Z;
  float zw = Z * W;

  mat[0] = 1.0f - 2.0f * (yy + zz);
  mat[1] = 2.0f * (xy - zw);
  mat[2] = 2.0f * (xz + yw);

  mat[3] = 2.0f * (xy + zw);
  mat[4] = 1.0f - 2.0f * (xx + zz);
  mat[5] = 2.0f * (yz - xw);

  mat[6] = 2.0f * (xz - yw);
  mat[7] = 2.0f * (yz + xw);
  mat[8] = 1.0f - 2.0f * (xx + yy);

  return mat;
}

std::array<float, 9> leapQuaternionToMatrix(LEAP_QUATERNION quaternion) {
  std::array<float, 4> quat = {quaternion.x, quaternion.y, quaternion.z,
                               quaternion.w};

  return quaternionToMatrix(quat);
}

// Inspired by
// https://github.com/ultraleap/UnityPlugin/blob/5323ddaa13c23bb8ceba7815b0786c195e922cc2/Packages/Tracking/Core/Runtime/Plugins/LeapCSharp/LeapTransform.cs#L233
std::array<float, 9> getBoneBasis(LEAP_VECTOR prevJoint,
                                  LEAP_QUATERNION rotation) {
  float d = getLeapQuaternionMagnitudeSquared(rotation);
  float s = 2.0f / d;
  float xs = rotation.x * s, ys = rotation.y * s, zs = rotation.z * s;
  float wx = rotation.w * xs, wy = rotation.w * ys, wz = rotation.w * zs;
  float xx = rotation.x * xs, xy = rotation.x * ys, xz = rotation.x * zs;
  float yy = rotation.y * ys, yz = rotation.y * zs, zz = rotation.z * zs;

  std::array<float, 9> mat;
  mat[0] = 1.0f - (yy + zz);
  mat[1] = xy + wz;
  mat[2] = xz - wy;

  mat[3] = xy - wz;
  mat[4] = 1.0f - (xx + zz);
  mat[5] = yz + wx;

  mat[6] = xz + wy;
  mat[7] = yz - wx;
  mat[8] = 1.0f - (xx + yy);

  return mat;
}

// Inspired by
// https://github.com/ultraleap/UnityPlugin/blob/5323ddaa13c23bb8ceba7815b0786c195e922cc2/Packages/Tracking/Core/Runtime/Plugins/LeapCSharp/LeapQuaternion.cs#L116
float getLeapQuaternionMagnitudeSquared(LEAP_QUATERNION quaternion) {
  return quaternion.x * quaternion.x + quaternion.y * quaternion.y +
         quaternion.z * quaternion.z + quaternion.w * quaternion.w;
}

std::array<float, 3> getBoneDirection(LEAP_BONE bone) {
  std::array<float, 3> direction;
  direction[0] = bone.next_joint.x - bone.prev_joint.x;
  direction[1] = bone.next_joint.y - bone.prev_joint.y;
  direction[2] = bone.next_joint.z - bone.prev_joint.z;

  float magnitude = getMagnitude(direction);
  direction[0] /= magnitude;
  direction[1] /= magnitude;
  direction[2] /= magnitude;

  return direction;
}

std::array<float, 3> getFingerDirection(LEAP_BONE tip, LEAP_BONE base) {
  std::array<float, 3> direction;

  direction[0] = tip.next_joint.x - base.prev_joint.x;
  direction[1] = tip.next_joint.y - base.prev_joint.y;
  direction[2] = tip.next_joint.z - base.prev_joint.z;

  float magnitude = getMagnitude(direction);
  direction[0] /= magnitude;
  direction[1] /= magnitude;
  direction[2] /= magnitude;

  return direction;
}

float getMagnitude(const std::array<float, 3> &vector) {
  return sqrt(pow(vector[0], 2) + pow(vector[1], 2) + pow(vector[2], 2));
}

int setBit(int data, int row) { return data |= 1 << row; }

int clearBit(int data, int row) { return data &= ~(1 << row); }

bool isBitSet(int data, int row) { return ((data >> row) & 1) == 1; }

float getAvgPointableWidth(LEAP_DIGIT finger) {
  return finger.metacarpal.width + finger.proximal.width +
         finger.intermediate.width + finger.distal.width / 4.0;
}

const char *ultraleapResultToCharArray(eLeapRS result) {
  switch (result) {
    case eLeapRS_Success:
      return "Success";
      break;
    case eLeapRS_TimestampTooEarly:
      return "Timestap too early";
      break;
    case eLeapRS_RoutineIsNotSeer:
      return "Routine is not Seer";
      break;
    case eLeapRS_NotConnected:
      return "Not connected";
      break;
    case eLeapRS_UnknownError:
      return "Unknown error";
      break;
    case eLeapRS_InvalidArgument:
      return "Invalid argument";
      break;
    case eLeapRS_InsufficientResources:
      return "Insufficient resources";
      break;
    case eLeapRS_InsufficientBuffer:
      return "Insufficient buffers";
      break;
    case eLeapRS_Timeout:
      return "Timeout";
      break;
    case eLeapRS_HandshakeIncomplete:
      return "Handshake incomplete";
      break;
    case eLeapRS_BufferSizeOverflow:
      return "Buffer size overflow";
      break;
    case eLeapRS_ProtocolError:
      return "Protocol error";
      break;
    case eLeapRS_InvalidClientID:
      return "Invalid client ID";
      break;
    case eLeapRS_UnexpectedClosed:
      return "Unexpected close";
      break;
    case eLeapRS_UnknownImageFrameRequest:
      return "Unknown image frame request";
      break;
    case eLeapRS_UnknownTrackingFrameID:
      return "Unknown tracking frame ID";
      break;
    case eLeapRS_ConcurrentPoll:
      return "Concurrent poll";
      break;
    case eLeapRS_NotAvailable:
      return "Not available";
      break;
    case eLeapRS_NotStreaming:
      return "Not streaming";
      break;
    case eLeapRS_CannotOpenDevice:
      return "Cannot open device";
      break;
    case eLeapRS_Unsupported:
      return "Unsupported";
      break;
    default:
      return "Result message conversion to string not implemented";
      break;
  }
}