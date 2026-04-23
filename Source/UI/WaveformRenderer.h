#pragma once

#include <JuceHeader.h>
#include <juce_opengl/juce_opengl.h>
#include <vector>
#include <array>

// Renders a single waveform using OpenGL with gradient fill, glow, and edge line.
// All GL state management is encapsulated here.
class WaveformRenderer
{
public:
    WaveformRenderer() = default;
    ~WaveformRenderer() = default;

    // Called on GL thread when context is created
    void initialize(juce::OpenGLContext& context);

    // Called on GL thread when context is closing
    void shutdown();

    // Render a waveform. Call from renderOpenGL().
    // samples: mono float array (-1..1)
    // numSamples: length of samples array
    // bounds: pixel rectangle for this waveform within the editor
    // editorWidth/Height: full editor dimensions
    // edgeColor: bright accent color for the waveform edge
    // renderScale: HiDPI factor from context.getRenderingScale()
    void render(const float* samples, int numSamples,
                juce::Rectangle<int> bounds,
                int editorWidth, int editorHeight,
                juce::Colour edgeColor,
                float renderScale);

private:
    void createShaders(juce::OpenGLContext& context);

    std::unique_ptr<juce::OpenGLShaderProgram> shader;
    GLuint fillVBO = 0;
    GLuint edgeVBO = 0;

    std::vector<float> fillVertexData;
    std::vector<float> edgeVertexData;

    bool initialized = false;
};
