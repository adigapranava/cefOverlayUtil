#pragma once

#include <mutex>
#include <condition_variable>
#include <vector>
#include <cstdint>
#include <chrono>

class FrameQueue {
public:
    FrameQueue();
    ~FrameQueue();

    // Store a new frame and notify any waiters.
    // Dimensions should match the rendering size.
    void PushFrame(const void* buffer, int width, int height);

    // Retrieve the latest frame. If `wait_if_empty` is true, block until a frame is available.
    // Returns true if a frame was retrieved.
    bool PopFrame(std::vector<uint8_t>& out_buffer, int& out_width, int& out_height, bool wait_if_empty = true);

private:
    std::mutex mutex_;
    std::condition_variable cond_var_;
    
    std::vector<uint8_t> frame_buffer_;
    int width_;
    int height_;
    bool has_frame_;
};
