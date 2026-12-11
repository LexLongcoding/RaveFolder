// Rave Folder - lock-free capture for the oscilloscope
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <array>
#include <atomic>

namespace rave
{
    // The audio thread pushes (input, output) pairs; the UI copies the latest N.
    // Single writer, any number of readers; a reader may see a sample being
    // overwritten at the very oldest edge, which only matters for one pixel.
    class ScopeBuffer
    {
    public:
        static constexpr int size = 16384;
        static constexpr int mask = size - 1;

        void push (float in, float out) noexcept
        {
            const int w = writePos.load (std::memory_order_relaxed);
            inBuf[static_cast<size_t> (w)].store (in, std::memory_order_relaxed);
            outBuf[static_cast<size_t> (w)].store (out, std::memory_order_relaxed);
            writePos.store ((w + 1) & mask, std::memory_order_release);
        }

        // Copies the most recent `count` samples (oldest first).
        void copyLatest (int count, float* in, float* out) const noexcept
        {
            if (count > size - 256) count = size - 256;
            const int w = writePos.load (std::memory_order_acquire);
            for (int i = 0; i < count; ++i)
            {
                const auto idx = static_cast<size_t> ((w - count + i) & mask);
                in[i]  = inBuf[idx].load (std::memory_order_relaxed);
                out[i] = outBuf[idx].load (std::memory_order_relaxed);
            }
        }

    private:
        std::array<std::atomic<float>, size> inBuf {}, outBuf {};
        std::atomic<int> writePos { 0 };
    };
}
