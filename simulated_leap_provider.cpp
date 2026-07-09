#include "tracking_provider.h"

#include <math.h>
#include <stdio.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

class SimulatedLeapProvider : public TrackingProvider {
  std::thread sim_thread;
  std::atomic<bool> running{false};
  std::function<void(const LEAP_TRACKING_EVENT *)> callback;

  void simulationLoop() {
    running = true;
    auto start_time = std::chrono::steady_clock::now();
    uint64_t frame_id = 0;

    while (running) {
      auto now = std::chrono::steady_clock::now();
      double t = std::chrono::duration<double>(now - start_time).count();

      LEAP_TRACKING_EVENT event = {};
      event.info.timestamp = static_cast<int64_t>(t * 1000000.0);
      event.tracking_frame_id = ++frame_id;
      event.framerate = 60.0f;
      event.nHands = 1;

      LEAP_HAND hand = {};
      hand.id = 1;
      hand.type = eLeapHandType_Right;
      hand.confidence = 1.0f;
      hand.visible_time = static_cast<uint64_t>(t * 1000000.0);
      hand.grab_angle = 0;
      hand.grab_strength = 0;
      hand.pinch_distance = 50.0f;
      hand.pinch_strength = 0;

      // Move palm in a circle
      hand.palm.position.x = sinf(t * 2.0f) * 100.0f;
      hand.palm.position.y = 150.0f + cosf(t * 2.0f) * 50.0f;
      hand.palm.position.z = 0;

      hand.palm.velocity.x = cosf(t * 2.0f) * 200.0f;
      hand.palm.velocity.y = -sinf(t * 2.0f) * 100.0f;
      hand.palm.velocity.z = 0;

      hand.palm.normal.x = 0;
      hand.palm.normal.y = -1;
      hand.palm.normal.z = 0;

      hand.palm.direction.x = 0;
      hand.palm.direction.y = 0;
      hand.palm.direction.z = -1;

      hand.palm.width = 85.0f;

      // Fake arm
      hand.arm.prev_joint.x = hand.palm.position.x;
      hand.arm.prev_joint.y = hand.palm.position.y - 200.0f;
      hand.arm.prev_joint.z = hand.palm.position.z;
      hand.arm.next_joint = hand.palm.position;
      hand.arm.width = 60.0f;
      hand.arm.rotation.w = 1.0f;

      // Fake rotation for arm so it doesn't assert/divide by zero in util
      hand.arm.rotation.x = 0.0f;
      hand.arm.rotation.y = 0.0f;
      hand.arm.rotation.z = 0.0f;
      hand.arm.rotation.w = 1.0f;

      // Fake digits to prevent crashes in utils and avoid 'nan' directions
      LEAP_DIGIT *digits[5] = {&hand.thumb, &hand.index, &hand.middle,
                               &hand.ring, &hand.pinky};

      for (int i = 0; i < 5; ++i) {
        LEAP_DIGIT *digit = digits[i];
        digit->finger_id = i;
        digit->is_extended = true;

        digit->metacarpal.rotation.w = 1.0f;
        digit->proximal.rotation.w = 1.0f;
        digit->intermediate.rotation.w = 1.0f;
        digit->distal.rotation.w = 1.0f;
        
        digit->metacarpal.width = 15.0f;
        digit->proximal.width = 15.0f;
        digit->intermediate.width = 15.0f;
        digit->distal.width = 15.0f;

        // Give the finger some length along the Z axis to establish direction
        float offsetX = (i - 2) * 20.0f;
        digit->metacarpal.prev_joint.x = hand.palm.position.x + offsetX;
        digit->metacarpal.prev_joint.y = hand.palm.position.y;
        digit->metacarpal.prev_joint.z = hand.palm.position.z;
        
        digit->distal.next_joint.x = hand.palm.position.x + offsetX;
        digit->distal.next_joint.y = hand.palm.position.y;
        digit->distal.next_joint.z = hand.palm.position.z - 60.0f;
      }

      event.pHands = &hand;

      if (callback) {
        callback(&event);
      }

      std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
  }

 public:
  ~SimulatedLeapProvider() override { stop(); }

  bool start() override {
    printf("Starting Simulated Leap Provider\n");
    sim_thread = std::thread(&SimulatedLeapProvider::simulationLoop, this);
    return true;
  }

  void stop() override {
    if (running) {
      running = false;
      if (sim_thread.joinable()) sim_thread.join();
    }
  }

  void setTrackingCallback(
      std::function<void(const LEAP_TRACKING_EVENT *)> cb) override {
    callback = cb;
  }

  void setTrackingMode(eLeapTrackingMode /*mode*/) override {
    // Ignore in simulation
  }
};

std::unique_ptr<TrackingProvider> createSimulatedLeapProvider() {
  return std::make_unique<SimulatedLeapProvider>();
}