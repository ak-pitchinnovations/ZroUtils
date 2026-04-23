#pragma once

#include <cmath>
#include <algorithm>
#include <vector>

namespace zroutil {
namespace dsp {

// High-quality stutterizer with circular buffer and raised-cosine crossfade.
// No JUCE dependency. All processing at double precision.
// Supports free-running Hz rate and tempo-synced division modes.
struct Stutterizer
{
    static constexpr int kMaxChannels = 2;
    static constexpr int kMaxBufferSize = 1536000; // 2s at 4x OS of 192kHz
    static constexpr int kMinSegmentLength = 64;
    static constexpr int kMaxCrossfadeLength = 256;

    // Circular buffer per channel
    std::vector<double> buffer[kMaxChannels];
    int bufferSize = 0;
    int writePos = 0;

    // Playback state
    int readPos = 0;            // integer read position within segment
    int segmentStart = 0;       // where the current segment begins in circular buffer
    int segmentLength = 4410;   // length of current segment in samples
    int newSegmentLength = 4410;// pending segment length (applied on next loop)
    int crossfadeLength = 256;  // crossfade region at loop boundary
    bool segmentCaptured = false;

    // Rate state
    double currentSampleRate = 44100.0;

    void prepare(double sampleRate, int /*maxBlockSize*/)
    {
        currentSampleRate = sampleRate;
        bufferSize = static_cast<int>(sampleRate * 2.0); // 2 seconds
        bufferSize = std::min(bufferSize, kMaxBufferSize);

        for (int ch = 0; ch < kMaxChannels; ++ch)
        {
            buffer[ch].resize(static_cast<size_t>(bufferSize), 0.0);
        }

        reset();
    }

    void reset()
    {
        for (int ch = 0; ch < kMaxChannels; ++ch)
            std::fill(buffer[ch].begin(), buffer[ch].end(), 0.0);

        writePos = 0;
        readPos = 0;
        segmentStart = 0;
        segmentCaptured = false;
    }

    // Set stutter rate from free-running Hz value
    void updateRate(double rateHz, double sampleRate)
    {
        if (rateHz < 0.1) rateHz = 0.1;
        int len = static_cast<int>(sampleRate / rateHz);
        len = std::clamp(len, kMinSegmentLength, bufferSize - 1);
        newSegmentLength = len;
        crossfadeLength = std::min(len / 4, kMaxCrossfadeLength);
        crossfadeLength = std::max(crossfadeLength, 16);
    }

    // Set stutter rate from tempo-synced division
    // divisionIndex: 0=1/1, 1=1/2, 2=1/4, 3=1/8, 4=1/16, 5=1/32
    void updateRateFromTempo(int divisionIndex, double bpm, double sampleRate)
    {
        if (bpm < 20.0) bpm = 20.0;
        if (bpm > 300.0) bpm = 300.0;

        // Beat fractions: 1/1=4 beats, 1/2=2, 1/4=1, 1/8=0.5, 1/16=0.25, 1/32=0.125
        static constexpr double beatFractions[6] = {4.0, 2.0, 1.0, 0.5, 0.25, 0.125};
        divisionIndex = std::clamp(divisionIndex, 0, 5);

        double beats = beatFractions[divisionIndex];
        double seconds = (60.0 / bpm) * beats;
        int len = static_cast<int>(sampleRate * seconds);
        len = std::clamp(len, kMinSegmentLength, bufferSize - 1);
        newSegmentLength = len;
        crossfadeLength = std::min(len / 4, kMaxCrossfadeLength);
        crossfadeLength = std::max(crossfadeLength, 16);
    }

    // Per-sample processing
    // Returns the stuttered (or dry) output for the given channel
    [[nodiscard]] double processSample(int channel, double input, double mix)
    {
        channel = std::clamp(channel, 0, kMaxChannels - 1);

        // Always write input into circular buffer
        buffer[channel][static_cast<size_t>(writePos)] = input;

        // Only advance writePos on channel 0 (once per sample, not per channel)
        if (channel == 0)
        {
            // Check if we need to capture a new segment / advance read
            advancePlayback();
        }

        if (mix < 0.001)
            return input;

        // Read from the circular buffer at the segment position
        int readIdx = (segmentStart + readPos) % bufferSize;
        double stutterSample = buffer[channel][static_cast<size_t>(readIdx)];

        // Apply crossfade at the end of the segment
        int distFromEnd = segmentLength - readPos;
        if (distFromEnd <= crossfadeLength && crossfadeLength > 0)
        {
            // Crossfade: blend current position (fading out) with segment start (fading in)
            double fadePos = static_cast<double>(crossfadeLength - distFromEnd)
                             / static_cast<double>(crossfadeLength);
            // Raised cosine window (Hann)
            double fadeIn = 0.5 * (1.0 - std::cos(3.14159265358979323846 * fadePos));
            double fadeOut = 1.0 - fadeIn;

            // Read from the beginning of the segment for the fade-in portion
            int startReadIdx = (segmentStart + (readPos - segmentLength + crossfadeLength)) % bufferSize;
            if (startReadIdx < 0) startReadIdx += bufferSize;
            double startSample = buffer[channel][static_cast<size_t>(startReadIdx)];

            stutterSample = stutterSample * fadeOut + startSample * fadeIn;
        }

        // Dry/wet mix
        return input * (1.0 - mix) + stutterSample * mix;
    }

private:
    void advancePlayback()
    {
        // Advance write position
        writePos = (writePos + 1) % bufferSize;

        // If no segment captured yet, capture now
        if (!segmentCaptured)
        {
            captureSegment();
            return;
        }

        // Advance read position
        readPos++;

        // When we reach the end of the segment, re-trigger
        if (readPos >= segmentLength)
        {
            // Apply any pending segment length change
            segmentLength = newSegmentLength;
            crossfadeLength = std::min(segmentLength / 4, kMaxCrossfadeLength);
            crossfadeLength = std::max(crossfadeLength, 16);

            // Capture fresh audio for the new segment
            captureSegment();
        }
    }

    void captureSegment()
    {
        // The segment starts at the current write position minus the segment length
        // This captures the most recently written audio
        segmentStart = writePos - newSegmentLength;
        if (segmentStart < 0) segmentStart += bufferSize;

        segmentLength = newSegmentLength;
        readPos = 0;
        segmentCaptured = true;
    }
};

} // namespace dsp
} // namespace zroutil
