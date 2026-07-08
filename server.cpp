#include "server.h"

#include <inttypes.h>
#include <libwebsockets.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

#include "utils.h"

//--------------------| SERVER STATE

namespace {

volatile int keep_running = 1;

//--------------------| HAND TRACKING

LEAP_CONNECTION connectionHandle = NULL;
LEAP_TRACKING_EVENT frame = {0};
LEAP_TRACKING_EVENT *currentFrame = &frame;
std::vector<LEAP_HAND> hands;

pthread_t ultraleap_thread;
pthread_mutex_t ultraleap_lock;
volatile bool ultraleap_thread_running = false;

uint64_t previousEventID = 0;

void handleTrackingEvent(const LEAP_TRACKING_EVENT *event) {
  pthread_mutex_lock(&ultraleap_lock);

  bool nHandsChanged = event->nHands != currentFrame->nHands;

  memcpy(currentFrame, event, sizeof(LEAP_TRACKING_EVENT));

  // Reallocate the hands array if the number of hands have changed
  if (nHandsChanged) {
    hands.resize(event->nHands);
  }

  if (event->nHands > 0) {
    memcpy(hands.data(), event->pHands, event->nHands * sizeof(LEAP_HAND));
  }

  if (hands.empty()) {
    currentFrame->pHands = NULL;
  } else {
    currentFrame->pHands = hands.data();
  }

  pthread_mutex_unlock(&ultraleap_lock);
}

void *serviceMessageLoop(void *vargp) {
  LEAP_CONNECTION_MESSAGE msg;
  eLeapRS result;

  ultraleap_thread_running = true;
  while (ultraleap_thread_running) {
    result = LeapPollConnection(connectionHandle, 1000, &msg);

    if (result != eLeapRS_Success && result != eLeapRS_Timeout) {
      printf("%s\n", ultraleapResultToCharArray(result));
    }

    if (!ultraleap_thread_running) {
      break;
    }

    switch (msg.type) {
      case eLeapEventType_Connection:
        printf("Connected.\n");
        break;
      case eLeapEventType_Tracking:
        handleTrackingEvent(msg.tracking_event);
        break;
      default:
        break;
    }
  }

  return NULL;
}

void *allocate(uint32_t size, eLeapAllocatorType typeHint, void *state) {
  void *ptr = malloc(size);
  return ptr;
}

void deallocate(void *ptr, void *state) {
  if (!ptr) return;
  free(ptr);
}

//--------------------| WEBSOCKETS CALLBACKS

int callback_websocket(struct lws *wsi, enum lws_callback_reasons reason,
                       void *user, void *in, size_t len) {
  switch (reason) {
    case LWS_CALLBACK_ESTABLISHED:  // just log message that someone is
                                    // connecting
      printf("connection established\n");

      char uribuf[32];  // Store path of uri
      if (lws_hdr_copy(wsi, uribuf, sizeof(uribuf), WSI_TOKEN_GET_URI) > 0) {
        bool flag = !strcmp(uribuf, "/v6.json");
        if (flag) {
          lwsl_notice("Client connect!\n");
        } else {
          lws_set_timeout(
              wsi, NO_PENDING_TIMEOUT,
              LWS_TO_KILL_ASYNC);  // Close the current connection immediately
          lwsl_notice("Client connect Refuse !!\n");
          return 0;
        }
      }

      // Set the first bit to 0 so we will send the version on the next frame
      *((int *)user) = clearBit(*((int *)user), NEW);

      lws_callback_on_writable(wsi);
      break;
    case LWS_CALLBACK_RECEIVE: {  // the funny part
      // log what we received and what we're going to send as a response.
      // that disco syntax `%.*s` is used to print just a part of our buffer
      // http://stackoverflow.com/questions/5189071/print-part-of-char-array
      printf("received data: %.*s\n", (int)len, (char *)in);

      std::string answer((char *)in, len);

      if (answer == "{\"focused\":true}") {
        *((int *)user) = setBit(*((int *)user), FOCUSED);

        // Program next send
        lws_callback_on_writable(wsi);
      } else if (answer == "{\"focused\":false}") {
        *((int *)user) = clearBit(*((int *)user), FOCUSED);
      } else if (answer == "{\"background\":true}") {
        *((int *)user) = setBit(*((int *)user), BACKGROUND);

        // Program next send
        lws_callback_on_writable(wsi);
      } else if (answer == "{\"background\":false}") {
        *((int *)user) = clearBit(*((int *)user), BACKGROUND);
      } else if (answer == "{\"optimizeHMD\":true}") {
        LeapSetTrackingMode(connectionHandle, eLeapTrackingMode_HMD);
      } else if (answer == "{\"optimizeScreentop\":true}") {
        LeapSetTrackingMode(connectionHandle, eLeapTrackingMode_ScreenTop);
      } else if (answer == "{\"optimizeHMD\":false}" ||
                 answer == "{\"optimizeScreentop\":false}") {
        LeapSetTrackingMode(connectionHandle, eLeapTrackingMode_Desktop);
      }

      break;
    }
    case LWS_CALLBACK_SERVER_WRITEABLE: {
      // Check if first bit is at zero
      if (!isBitSet(*((int *)user), NEW)) {
        printf("New user, need to send the 'version'\n");

        // Setting the first user bit to 1 so we won't send the version again
        *((int *)user) = setBit(*((int *)user), NEW);
        *((int *)user) = setBit(*((int *)user), BACKGROUND);

        // Create buffer
        std::vector<unsigned char> buf(LWS_SEND_BUFFER_PRE_PADDING + 16 +
                                       LWS_SEND_BUFFER_POST_PADDING);

        int len = snprintf((char *)&buf[LWS_SEND_BUFFER_PRE_PADDING], 16,
                           "{\"version\":6}");

        // Send data
        lws_write(wsi, &buf[LWS_SEND_BUFFER_PRE_PADDING], len, LWS_WRITE_TEXT);

        // Program next send
        lws_callback_on_writable(wsi);

        return 0;
      }

      // Check if client is in focus and want background frames, if it does not
      // we stop sending frames
      if (!isBitSet(*((int *)user), FOCUSED) &&
          !isBitSet(*((int *)user), BACKGROUND)) {
        return 0;
      }

      // Lock access to data (we'll read it)
      pthread_mutex_lock(&ultraleap_lock);

      if (currentFrame == NULL ||
          currentFrame->tracking_frame_id == previousEventID) {
        // Unlock access to data
        pthread_mutex_unlock(&ultraleap_lock);

        // Program next send
        lws_callback_on_writable(wsi);

        return 0;
      }

      previousEventID = currentFrame->tracking_frame_id;

      // Create buffer
      std::vector<unsigned char> buf(LWS_SEND_BUFFER_PRE_PADDING +
                                     LEAP_FRAME_MAX_SIZE +
                                     LWS_SEND_BUFFER_POST_PADDING);

      // Fill data
      int len =
          leapFrameToJSON(currentFrame, hands.empty() ? NULL : hands.data(),
                          (char *)&buf[LWS_SEND_BUFFER_PRE_PADDING]);

      // Unlock access to data
      pthread_mutex_unlock(&ultraleap_lock);

      // Send data
      lws_write(wsi, &buf[LWS_SEND_BUFFER_PRE_PADDING], len, LWS_WRITE_TEXT);

      // Program next send
      lws_callback_on_writable(wsi);

      break;
    }
    default:
      break;
  }

  return 0;
}

struct lws_protocols protocols[] = {
    {"v6.json", callback_websocket, 1 * sizeof(int)},
    {
        NULL, NULL, 0 /* End of list */
    }};

}  // namespace

void stop_server() { keep_running = 0; }

//--------------------| MAIN PROGRAM

int run_server(void) {
  eLeapRS result = LeapCreateConnection(NULL, &connectionHandle);
  if (result == eLeapRS_Success) {
    result = LeapOpenConnection(connectionHandle);
    if (result == eLeapRS_Success) {
      {
        LEAP_ALLOCATOR allocator = {allocate, deallocate, NULL};
        LeapSetAllocator(connectionHandle, &allocator);
      }

      // Create the message poll thread and the data mutex
      pthread_mutex_init(&ultraleap_lock, NULL);
      pthread_create(&ultraleap_thread, NULL, serviceMessageLoop, NULL);
    } else {
      printf("LeapOpenConnection failed with: %s\n",
             ultraleapResultToCharArray(result));
    }
  } else {
    printf("LeapCreateConnection failed with: %s\n",
           ultraleapResultToCharArray(result));
  }

  // server url will be http://localhost:6437
  int port = 6437;
  struct lws_context *context;
  struct lws_context_creation_info context_info;
  memset(&context_info, 0, sizeof(context_info));
  context_info.port = port;
  context_info.protocols = protocols;
  context_info.gid = (gid_t)-1;
  context_info.uid = (uid_t)-1;
  // create lws context representing this server
  context = lws_create_context(&context_info);

  if (context == NULL) {
    fprintf(stderr, "lws init failed\n");
    return -1;
  }

  printf("Starting server...\n");

  // loop until signaled to stop
  while (keep_running) {
    lws_service(context, 50);  // Use a timeout so we can check keep_running
  }

  printf("Shutting down...\n");
  lws_context_destroy(context);

  ultraleap_thread_running = false;
  pthread_join(ultraleap_thread, NULL);
  pthread_mutex_destroy(&ultraleap_lock);

  LeapCloseConnection(connectionHandle);
  LeapDestroyConnection(connectionHandle);

  return 0;
}