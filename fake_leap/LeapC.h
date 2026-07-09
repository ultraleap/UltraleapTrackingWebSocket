#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _LEAP_VECTOR {
  float x;
  float y;
  float z;
} LEAP_VECTOR;

typedef struct _LEAP_QUATERNION {
  float x;
  float y;
  float z;
  float w;
} LEAP_QUATERNION;

typedef struct _LEAP_BONE {
  LEAP_VECTOR prev_joint;
  LEAP_VECTOR next_joint;
  float width;
  LEAP_QUATERNION rotation;
} LEAP_BONE;

typedef struct _LEAP_DIGIT {
  int32_t finger_id;
  LEAP_BONE metacarpal;
  LEAP_BONE proximal;
  LEAP_BONE intermediate;
  LEAP_BONE distal;
  float width;
  float length;
  bool is_extended;
} LEAP_DIGIT;

typedef struct _LEAP_PALM {
  LEAP_VECTOR position;
  LEAP_VECTOR stabilized_position;
  LEAP_VECTOR velocity;
  LEAP_VECTOR normal;
  float width;
  LEAP_VECTOR direction;
} LEAP_PALM;

typedef enum _eLeapHandType {
  eLeapHandType_Left,
  eLeapHandType_Right
} eLeapHandType;

typedef struct _LEAP_HAND {
  uint32_t id;
  uint32_t flags;
  eLeapHandType type;
  float confidence;
  uint64_t visible_time;
  float pinch_distance;
  float grab_angle;
  float pinch_strength;
  float grab_strength;
  LEAP_PALM palm;
  LEAP_DIGIT digits[5];
  LEAP_BONE arm;
} LEAP_HAND_TMP;

// utils.cpp accesses fingers by name:
typedef struct _LEAP_HAND_ACTUAL {
  uint32_t id;
  uint32_t flags;
  eLeapHandType type;
  float confidence;
  uint64_t visible_time;
  float pinch_distance;
  float grab_angle;
  float pinch_strength;
  float grab_strength;
  LEAP_PALM palm;
  union {
    struct {
      LEAP_DIGIT thumb;
      LEAP_DIGIT index;
      LEAP_DIGIT middle;
      LEAP_DIGIT ring;
      LEAP_DIGIT pinky;
    };
    LEAP_DIGIT digits[5];
  };
  LEAP_BONE arm;
} LEAP_HAND;

typedef struct _LEAP_FRAME_HEADER {
  int64_t timestamp;
} LEAP_FRAME_HEADER;

typedef struct _LEAP_TRACKING_EVENT {
  LEAP_FRAME_HEADER info;
  int64_t tracking_frame_id;
  uint32_t nHands;
  float framerate;
  LEAP_HAND* pHands;
} LEAP_TRACKING_EVENT;

typedef enum _eLeapRS {
  eLeapRS_Success = 0,
  eLeapRS_UnknownError,
  eLeapRS_InvalidArgument,
  eLeapRS_InsufficientResources,
  eLeapRS_InsufficientBuffer,
  eLeapRS_Timeout,
  eLeapRS_NotConnected,
  eLeapRS_HandshakeIncomplete,
  eLeapRS_BufferSizeOverflow,
  eLeapRS_ProtocolError,
  eLeapRS_InvalidClientID,
  eLeapRS_UnexpectedClosed,
  eLeapRS_UnknownImageFrameRequest,
  eLeapRS_UnknownTrackingFrameID,
  eLeapRS_RoutineIsNotSeer,
  eLeapRS_TimestampTooEarly,
  eLeapRS_ConcurrentPoll,
  eLeapRS_NotAvailable,
  eLeapRS_NotStreaming,
  eLeapRS_CannotOpenDevice,
  eLeapRS_Unsupported
} eLeapRS;

typedef enum _eLeapTrackingMode {
  eLeapTrackingMode_Desktop,
  eLeapTrackingMode_HMD,
  eLeapTrackingMode_ScreenTop
} eLeapTrackingMode;

typedef struct _LEAP_CONNECTION* LEAP_CONNECTION;

typedef struct _LEAP_CONNECTION_MESSAGE {
  uint32_t type;
  LEAP_TRACKING_EVENT* tracking_event;
} LEAP_CONNECTION_MESSAGE;

typedef enum _eLeapEventType {
  eLeapEventType_None = 0,
  eLeapEventType_Connection,
  eLeapEventType_Tracking
} eLeapEventType;

typedef enum _eLeapAllocatorType {
  eLeapAllocatorType_Whatever
} eLeapAllocatorType;

typedef struct _LEAP_ALLOCATOR {
  void* (*allocate)(uint32_t size, eLeapAllocatorType typeHint, void* state);
  void (*deallocate)(void* ptr, void* state);
  void* state;
} LEAP_ALLOCATOR;

eLeapRS LeapCreateConnection(void* config, LEAP_CONNECTION* pConnection);
eLeapRS LeapOpenConnection(LEAP_CONNECTION connection);
eLeapRS LeapPollConnection(LEAP_CONNECTION connection, uint32_t timeout, LEAP_CONNECTION_MESSAGE *evt);
void LeapSetAllocator(LEAP_CONNECTION connection, const LEAP_ALLOCATOR* allocator);
void LeapSetTrackingMode(LEAP_CONNECTION connection, eLeapTrackingMode mode);
void LeapCloseConnection(LEAP_CONNECTION connection);
void LeapDestroyConnection(LEAP_CONNECTION connection);

#ifdef __cplusplus
}
#endif