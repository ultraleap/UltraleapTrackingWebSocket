#include "tracking_provider.h"

#include <memory>
#include <stdio.h>

#ifdef USE_REAL_LEAP

#include <pthread.h>
#include <stdlib.h>

#include <atomic>
#include <chrono>
#include <thread>

#include "utils.h"

namespace {
void *allocate(uint32_t size, eLeapAllocatorType /*typeHint*/,
               void * /*state*/) {
  return malloc(size);
}
void deallocate(void *ptr, void * /*state*/) {
  if (ptr) free(ptr);
}
}  // namespace

class RealLeapProvider : public TrackingProvider {
  LEAP_CONNECTION connectionHandle = nullptr;
  pthread_t ultraleap_thread;
  std::atomic<bool> ultraleap_thread_running{false};
  std::atomic<bool> is_connected{false};
  std::function<void(const LEAP_TRACKING_EVENT *)> callback;

  static void *serviceMessageLoop(void *arg) {
    auto *provider = static_cast<RealLeapProvider *>(arg);
    provider->ultraleap_thread_running = true;
    while (provider->ultraleap_thread_running) {
      LEAP_CONNECTION_MESSAGE msg = {};
      eLeapRS result =
          LeapPollConnection(provider->connectionHandle, 1000, &msg);

      if (result != eLeapRS_Success && result != eLeapRS_Timeout) {
        fprintf(stderr, "%s\n", leapResultToString(result));
      }

      if (!provider->ultraleap_thread_running) break;

      if (result == eLeapRS_Success) {
        switch (msg.type) {
          case eLeapEventType_Connection:
            printf("Connected to Leap Service...\n");
            break;
          case eLeapEventType_Device:
            printf("Leap Device attached!\n");
            provider->is_connected = true;
            break;
          case eLeapEventType_Tracking:
            if (provider->callback) {
              provider->callback(msg.tracking_event);
            }
            break;
          default:
            break;
        }
      }
    }
    return nullptr;
  }

 public:
  ~RealLeapProvider() override { stop(); }

  bool start() override {
    eLeapRS result = LeapCreateConnection(nullptr, &connectionHandle);
    if (result != eLeapRS_Success) {
      fprintf(stderr, "LeapCreateConnection failed with: %s\n",
              leapResultToString(result));
      return false;
    }
    result = LeapOpenConnection(connectionHandle);
    if (result != eLeapRS_Success) {
      fprintf(stderr, "LeapOpenConnection failed with: %s\n",
              leapResultToString(result));
      LeapDestroyConnection(connectionHandle);
      return false;
    }

    LEAP_ALLOCATOR allocator = {allocate, deallocate, nullptr};
    LeapSetAllocator(connectionHandle, &allocator);

    pthread_create(&ultraleap_thread, nullptr, serviceMessageLoop, this);

    // Wait up to 3 seconds for a physical hardware device to attach
    for (int i = 0; i < 30; ++i) {
      if (is_connected) return true;
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    fprintf(stderr, "Timeout waiting for physical Leap device to attach! Aborting.\n");
    return false;
  }

  void stop() override {
    if (ultraleap_thread_running) {
      ultraleap_thread_running = false;
      pthread_join(ultraleap_thread, nullptr);
      LeapCloseConnection(connectionHandle);
      LeapDestroyConnection(connectionHandle);
    }
  }

  void setTrackingCallback(
      std::function<void(const LEAP_TRACKING_EVENT *)> cb) override {
    callback = cb;
  }

  void setTrackingMode(eLeapTrackingMode mode) override {
    if (connectionHandle) LeapSetTrackingMode(connectionHandle, mode);
  }
};

std::unique_ptr<TrackingProvider> createRealLeapProvider() {
  return std::make_unique<RealLeapProvider>();
}

#else

std::unique_ptr<TrackingProvider> createRealLeapProvider() {
  printf(
      "Real LeapProvider is not supported in this build! Falling back to "
      "simulation.\n");
  return createSimulatedLeapProvider();
}

#endif
