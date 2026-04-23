#include "WaveformRenderer.h"

using namespace juce::gl;

// Old-style GLSL (JUCE translate functions convert to v3/v4 automatically)
static const char* vertexShaderSrc = R"(
    attribute vec2 aPosition;
    attribute float aType;

    uniform vec4 uBounds;    // x, y, w, h in normalized 0..1 coords
    varying float vNormY;

    void main()
    {
        // aPosition.x: 0..1 across the waveform
        // aPosition.y: sample value -1..1
        // aType: 0 = baseline, 1 = waveform edge

        float screenX = uBounds.x + aPosition.x * uBounds.z;

        // Map sample value to vertical position within bounds
        // Baseline is at center, waveform extends up/down
        float centerY = uBounds.y + uBounds.w * 0.5;
        float sampleY = centerY + aPosition.y * uBounds.w * 0.45;

        // For baseline vertices (aType=0), snap to center
        float finalY = mix(centerY, sampleY, aType);

        // Convert to clip space (-1..1), note: GL has Y up
        gl_Position = vec4(screenX * 2.0 - 1.0, finalY * 2.0 - 1.0, 0.0, 1.0);

        vNormY = aType * abs(aPosition.y);
    }
)";

static const char* fragmentShaderSrc = R"(
    uniform vec4 uEdgeColor;
    uniform float uMode;  // 0 = fill, 1 = edge line, 2 = glow
    varying float vNormY;

    void main()
    {
        if (uMode < 0.5)
        {
            // Fill mode: gradient from transparent at baseline to accent at edge
            float alpha = vNormY * 0.45;
            gl_FragColor = vec4(uEdgeColor.rgb, alpha);
        }
        else if (uMode < 1.5)
        {
            // Edge line mode: bright accent
            gl_FragColor = vec4(uEdgeColor.rgb, 0.9);
        }
        else
        {
            // Glow mode: soft accent
            gl_FragColor = vec4(uEdgeColor.rgb, 0.15);
        }
    }
)";

void WaveformRenderer::initialize(juce::OpenGLContext& context)
{
    createShaders(context);

    glGenBuffers(1, &fillVBO);
    glGenBuffers(1, &edgeVBO);

    initialized = true;
}

void WaveformRenderer::shutdown()
{
    if (fillVBO != 0) { glDeleteBuffers(1, &fillVBO); fillVBO = 0; }
    if (edgeVBO != 0) { glDeleteBuffers(1, &edgeVBO); edgeVBO = 0; }
    shader.reset();
    initialized = false;
}

void WaveformRenderer::createShaders(juce::OpenGLContext& context)
{
    shader = std::make_unique<juce::OpenGLShaderProgram>(context);

    auto vertSrc = juce::OpenGLHelpers::translateVertexShaderToV3(vertexShaderSrc);
    auto fragSrc = juce::OpenGLHelpers::translateFragmentShaderToV3(fragmentShaderSrc);

    if (!shader->addVertexShader(vertSrc) ||
        !shader->addFragmentShader(fragSrc) ||
        !shader->link())
    {
        DBG("WaveformRenderer shader error: " + shader->getLastError());
        shader.reset();
    }
}

void WaveformRenderer::render(const float* samples, int numSamples,
                               juce::Rectangle<int> bounds,
                               int editorWidth, int editorHeight,
                               juce::Colour edgeColor,
                               float renderScale)
{
    if (!initialized || shader == nullptr || numSamples < 2)
        return;

    // Convert pixel bounds to normalized 0..1 coordinates
    // Note: GL has Y=0 at bottom, JUCE has Y=0 at top, so we flip Y
    const float nx = static_cast<float>(bounds.getX()) / static_cast<float>(editorWidth);
    const float ny = 1.0f - static_cast<float>(bounds.getBottom()) / static_cast<float>(editorHeight);
    const float nw = static_cast<float>(bounds.getWidth()) / static_cast<float>(editorWidth);
    const float nh = static_cast<float>(bounds.getHeight()) / static_cast<float>(editorHeight);

    // Generate fill vertices (triangle strip: baseline + edge alternating)
    fillVertexData.resize(static_cast<size_t>(numSamples) * 2 * 3); // 2 verts per sample, 3 floats each
    edgeVertexData.resize(static_cast<size_t>(numSamples) * 2);     // edge line: x, y per sample

    for (int i = 0; i < numSamples; ++i)
    {
        const float x = static_cast<float>(i) / static_cast<float>(numSamples - 1);
        const float y = std::clamp(samples[i], -1.0f, 1.0f);

        const size_t fi = static_cast<size_t>(i) * 6;
        // Baseline vertex (type=0)
        fillVertexData[fi + 0] = x;
        fillVertexData[fi + 1] = y;
        fillVertexData[fi + 2] = 0.0f;
        // Edge vertex (type=1)
        fillVertexData[fi + 3] = x;
        fillVertexData[fi + 4] = y;
        fillVertexData[fi + 5] = 1.0f;

        // Edge line vertex
        const size_t ei = static_cast<size_t>(i) * 2;
        edgeVertexData[ei + 0] = x;
        edgeVertexData[ei + 1] = y;
    }

    // Upload fill VBO
    glBindBuffer(GL_ARRAY_BUFFER, fillVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(fillVertexData.size() * sizeof(float)),
                 fillVertexData.data(), GL_DYNAMIC_DRAW);

    // Upload edge VBO
    glBindBuffer(GL_ARRAY_BUFFER, edgeVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(edgeVertexData.size() * sizeof(float)),
                 edgeVertexData.data(), GL_DYNAMIC_DRAW);

    shader->use();

    // Set uniforms
    shader->setUniform("uBounds", nx, ny, nw, nh);
    shader->setUniform("uEdgeColor",
                       edgeColor.getFloatRed(),
                       edgeColor.getFloatGreen(),
                       edgeColor.getFloatBlue(),
                       edgeColor.getFloatAlpha());

    const GLint posAttrib = glGetAttribLocation(shader->getProgramID(), "aPosition");
    const GLint typeAttrib = glGetAttribLocation(shader->getProgramID(), "aType");

    // Enable blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // --- Pass 1: Fill (triangle strip) ---
    shader->setUniform("uMode", 0.0f);
    glBindBuffer(GL_ARRAY_BUFFER, fillVBO);

    if (posAttrib >= 0)
    {
        glEnableVertexAttribArray(static_cast<GLuint>(posAttrib));
        glVertexAttribPointer(static_cast<GLuint>(posAttrib), 2, GL_FLOAT, GL_FALSE,
                              3 * static_cast<GLsizei>(sizeof(float)), nullptr);
    }
    if (typeAttrib >= 0)
    {
        glEnableVertexAttribArray(static_cast<GLuint>(typeAttrib));
        glVertexAttribPointer(static_cast<GLuint>(typeAttrib), 1, GL_FLOAT, GL_FALSE,
                              3 * static_cast<GLsizei>(sizeof(float)),
                              reinterpret_cast<void*>(2 * sizeof(float)));
    }

    glDrawArrays(GL_TRIANGLE_STRIP, 0, numSamples * 2);

    if (posAttrib >= 0) glDisableVertexAttribArray(static_cast<GLuint>(posAttrib));
    if (typeAttrib >= 0) glDisableVertexAttribArray(static_cast<GLuint>(typeAttrib));

    // --- Pass 2: Glow (thick line with additive blend) ---
    shader->setUniform("uMode", 2.0f);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // additive
    glLineWidth(std::min(6.0f * renderScale, 10.0f));

    glBindBuffer(GL_ARRAY_BUFFER, edgeVBO);
    if (posAttrib >= 0)
    {
        glEnableVertexAttribArray(static_cast<GLuint>(posAttrib));
        glVertexAttribPointer(static_cast<GLuint>(posAttrib), 2, GL_FLOAT, GL_FALSE,
                              2 * static_cast<GLsizei>(sizeof(float)), nullptr);
    }

    // For edge VBO we need to set aType to 1.0 via a constant attribute
    if (typeAttrib >= 0)
        glVertexAttrib1f(static_cast<GLuint>(typeAttrib), 1.0f);

    glDrawArrays(GL_LINE_STRIP, 0, numSamples);

    // --- Pass 3: Edge line (bright, thin) ---
    shader->setUniform("uMode", 1.0f);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // normal blend
    glLineWidth(std::min(2.0f * renderScale, 4.0f));

    glDrawArrays(GL_LINE_STRIP, 0, numSamples);

    if (posAttrib >= 0) glDisableVertexAttribArray(static_cast<GLuint>(posAttrib));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
}
