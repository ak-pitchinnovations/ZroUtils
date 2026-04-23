#pragma once

#include <JuceHeader.h>
#include <vector>

// Lock-free ring buffer for passing audio samples from the audio thread
// to the GUI/GL thread. Single-producer, single-consumer.
class AudioBufferFifo
{
public:
    explicit AudioBufferFifo(int capacity)
        : fifo(capacity), buffer(static_cast<size_t>(capacity), 0.0f)
    {
    }

    // Called from audio thread. Pushes mono samples.
    void push(const float* data, int numSamples)
    {
        const auto scope = fifo.write(numSamples);
        if (scope.blockSize1 > 0)
            std::memcpy(buffer.data() + scope.startIndex1, data,
                        static_cast<size_t>(scope.blockSize1) * sizeof(float));
        if (scope.blockSize2 > 0)
            std::memcpy(buffer.data() + scope.startIndex2, data + scope.blockSize1,
                        static_cast<size_t>(scope.blockSize2) * sizeof(float));
    }

    // Called from audio thread. Pushes a stereo buffer as mono ((L+R)*0.5).
    void pushStereoAsMono(const juce::AudioBuffer<float>& audioBuffer, int numSamples)
    {
        const int channels = audioBuffer.getNumChannels();
        const int n = std::min(numSamples, audioBuffer.getNumSamples());

        // Use a stack-sized temp buffer for the mono mix
        constexpr int kMaxBlock = 2048;
        float mono[kMaxBlock];
        int remaining = n;
        int offset = 0;

        while (remaining > 0)
        {
            const int chunk = std::min(remaining, kMaxBlock);

            if (channels == 1)
            {
                std::memcpy(mono, audioBuffer.getReadPointer(0) + offset,
                            static_cast<size_t>(chunk) * sizeof(float));
            }
            else
            {
                const float* L = audioBuffer.getReadPointer(0) + offset;
                const float* R = audioBuffer.getReadPointer(1) + offset;
                for (int i = 0; i < chunk; ++i)
                    mono[i] = (L[i] + R[i]) * 0.5f;
            }

            push(mono, chunk);
            offset += chunk;
            remaining -= chunk;
        }
    }

    // Called from GL/GUI thread. Returns the number of available samples.
    int getNumReady() const { return fifo.getNumReady(); }

    // Called from GL/GUI thread. Reads up to maxSamples into dest.
    // Returns the number of samples actually read.
    int pop(float* dest, int maxSamples)
    {
        const int available = fifo.getNumReady();
        const int toRead = std::min(available, maxSamples);
        if (toRead == 0) return 0;

        const auto scope = fifo.read(toRead);
        if (scope.blockSize1 > 0)
            std::memcpy(dest, buffer.data() + scope.startIndex1,
                        static_cast<size_t>(scope.blockSize1) * sizeof(float));
        if (scope.blockSize2 > 0)
            std::memcpy(dest + scope.blockSize1, buffer.data() + scope.startIndex2,
                        static_cast<size_t>(scope.blockSize2) * sizeof(float));
        return toRead;
    }

    void reset() { fifo.reset(); }

private:
    juce::AbstractFifo fifo;
    std::vector<float> buffer;
};
