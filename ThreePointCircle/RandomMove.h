#pragma once

#include "CircleDrawing.h"

#include <Windows.h>
#include <condition_variable>
#include <mutex>
#include <thread>

class RandomMove {
public:
    static constexpr UINT kFrameReady = WM_APP + 2;
    static constexpr std::size_t kFrameCount = 10;

    struct Area {
        int width;
        int height;
        int margin;
    };

    ~RandomMove();

    void start(HWND target, WPARAM generation, Area area, circle::Points previous);
    void stop();
    circle::Points frame(std::size_t index);

private:
    void run(HWND target, WPARAM generation, Area area, circle::Points previous, unsigned int seed);

    std::mutex m_mutex;
    std::condition_variable m_wake;
    std::thread m_thread;
    bool m_cancelled = false;
    std::array<circle::Points, kFrameCount> m_frames{};
};
