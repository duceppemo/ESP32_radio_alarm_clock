#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

// Scriptable stand-in for Wire. RadioTuner::readRdsStatus() is the one place
// this project talks to Wire directly rather than through a wrapped driver
// object: it writes a command, then reads the chip's response (one status
// byte while waiting for it to be ready, then the full 13).
//
// Tests queue the responses the "chip" should give, one per command, with
// queueResponse(). Each endTransmission() makes the next queued response
// the current one, which every requestFrom() until the next command then
// reads from the start -- same as the real chip, whose response can be
// re-read. With nothing queued a command gets no response at all
// (requestFrom() returns 0), which is also the default: a test that never
// touches this sees a bus where the chip doesn't answer.
class TwoWire {
 public:
  void beginTransmission(uint8_t) { outgoing_.clear(); }
  size_t write(uint8_t byte) {
    outgoing_.push_back(byte);
    return 1;
  }
  uint8_t endTransmission() {
    sent_.push_back(outgoing_);
    current_.clear();
    if (!queued_.empty()) {
      current_ = queued_.front();
      queued_.pop_front();
    }
    return 0;
  }
  uint8_t requestFrom(uint8_t, uint8_t count) {
    incoming_.assign(current_.begin(),
                     current_.begin() + (count < current_.size() ? count : current_.size()));
    readPos_ = 0;
    return static_cast<uint8_t>(incoming_.size());
  }
  int available() { return static_cast<int>(incoming_.size() - readPos_); }
  int read() { return readPos_ < incoming_.size() ? incoming_[readPos_++] : -1; }

  // --- test controls ---
  void queueResponse(const std::vector<uint8_t> &response) { queued_.push_back(response); }
  // Every command written so far, as the bytes of each transmission.
  const std::vector<std::vector<uint8_t>> &sent() const { return sent_; }
  void resetFake() {
    outgoing_.clear();
    incoming_.clear();
    current_.clear();
    queued_.clear();
    sent_.clear();
    readPos_ = 0;
  }

 private:
  std::vector<uint8_t> outgoing_;
  std::vector<uint8_t> incoming_;
  std::vector<uint8_t> current_;
  std::deque<std::vector<uint8_t>> queued_;
  std::vector<std::vector<uint8_t>> sent_;
  size_t readPos_ = 0;
};

inline TwoWire Wire;
