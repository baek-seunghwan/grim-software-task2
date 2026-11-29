#include "RandomMove.h"

#include <algorithm>
#include <chrono>
#include <random>
#include <stdexcept>

namespace {

bool allMoved(const circle::Points& previous, const circle::Points& next) noexcept {
    for (std::size_t i = 0; i < previous.size(); ++i) {
        if (previous[i] == next[i]) {
            return false;
        }
    }
    return true;
}

circle::Points randomPositions(RandomMove::Area area, const circle::Points& previous,
                               std::mt19937& engine) {
    const int left = (std::min)(area.margin, (area.width - 2) / 2);
    const int top = (std::min)(area.margin, (area.height - 2) / 2);
    const int right = area.width - 1 - left;
    const int bottom = area.height - 1 - top;
    std::uniform_int_distribution<int> randomX(left, right);
    std::uniform_int_distribution<int> randomY(top, bottom);

    for (int attempt = 0; attempt < 64; ++attempt) {
        circle::Points next{};
        for (auto& point : next) {
            point = {randomX(engine), randomY(engine)};
        }
        if (allMoved(previous, next) && circle::circleThrough(next)) {
            return next;
        }
    }

    // 캔버스가 아주 작아도 세 모서리를 선택하면 일직선이 되지 않는다.
    const std::array<circle::Point, 4> corners{{
        {left, top}, {right, top}, {right, bottom}, {left, bottom},
    }};
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const circle::Points next{corners[i], corners[(i + 1) % 4], corners[(i + 2) % 4]};
        if (allMoved(previous, next)) {
            return next;
        }
    }
    return previous;
}

} // namespace

RandomMove::~RandomMove() {
    stop();
}

void RandomMove::start(HWND target, WPARAM generation, Area area, circle::Points previous) {
    stop();
    if (area.width < 2 || area.height < 2 || area.margin < 0) {
        throw std::invalid_argument("Canvas is too small for random movement");
    }
    const auto seed = std::random_device{}();
    {
        const std::lock_guard<std::mutex> lock(m_mutex);
        m_cancelled = false;
    }
    m_thread = std::thread(&RandomMove::run, this, target, generation, area, previous, seed);
}

void RandomMove::stop() {
    {
        const std::lock_guard<std::mutex> lock(m_mutex);
        m_cancelled = true;
    }
    m_wake.notify_one();
    if (m_thread.joinable()) {
        m_thread.join();
    }
}

circle::Points RandomMove::frame(std::size_t index) {
    const std::lock_guard<std::mutex> lock(m_mutex);
    return m_frames[index];
}

void RandomMove::run(HWND target, WPARAM generation, Area area, circle::Points previous, unsigned int seed) {
    using namespace std::chrono_literals;
    std::mt19937 engine(seed);
    auto deadline = std::chrono::steady_clock::now();
    const auto cancelled = [this] { return m_cancelled; };
    std::unique_lock<std::mutex> lock(m_mutex);
    for (std::size_t index = 0; index < kFrameCount; ++index) {
        deadline += 500ms;
        if (m_wake.wait_until(lock, deadline, cancelled)) {
            return;
        }
        lock.unlock();
        previous = randomPositions(area, previous, engine);
        lock.lock();
        if (m_cancelled) {
            return;
        }
        m_frames[index] = previous;
        while (!::PostMessageW(target, kFrameReady, generation, static_cast<LPARAM>(index))) {
            if (m_wake.wait_for(lock, 10ms, cancelled)) {
                return;
            }
        }
    }
}
