#pragma once

#include <LeapC.h>

#include <functional>
#include <memory>

class TrackingProvider {
 public:
  virtual ~TrackingProvider() = default;

  // Start the tracking provider (e.g. open connection, start polling thread)
  virtual bool start() = 0;

  // Stop the tracking provider
  virtual void stop() = 0;

  // Set the callback for when a new tracking frame is received
  virtual void setTrackingCallback(
      std::function<void(const LEAP_TRACKING_EVENT *)> callback) = 0;

  // Set the tracking mode (Desktop, HMD, ScreenTop)
  virtual void setTrackingMode(eLeapTrackingMode mode) = 0;
};

// Factory functions
std::unique_ptr<TrackingProvider> createRealLeapProvider();
std::unique_ptr<TrackingProvider> createSimulatedLeapProvider();
