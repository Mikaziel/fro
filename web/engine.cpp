#include "../bouquet.hpp"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

// Wrap the WASM memory directly. The desktop renderer supplies BGRA pixels
// but browser ImageData requires RGBA, even on little-endian machines.
EM_JS(void, present, (const unsigned* pixels, int w, int h), {
    const rgba = new Uint8ClampedArray(HEAPU8.buffer, pixels, w * h * 4);
    Module['context'].putImageData(new ImageData(rgba, w, h), 0, 0);
});

extern "C" EMSCRIPTEN_KEEPALIVE void frame(double seconds, int roses) {
    // Each worker has a single bouquet for its entire lifetime.
    static fro::Bouquet bouquet(roses ? fro::Arrangement::Roses : fro::Arrangement::Lilies);
    static unsigned rgba[fro::width * fro::height];
    const auto* pixels = bouquet.draw(seconds);
    for (int i = 0; i < fro::width * fro::height; ++i) {
        auto p = pixels[i];
        rgba[i] = (p & 0xff00ff00u) | ((p & 255) << 16) | ((p >> 16) & 255);
    }
    present(rgba, fro::width, fro::height);
}

#else
#include <cstdio>
#include <string>

// Render a lighter, automatic fallback for older browsers at build time.
int main(int argc, char** argv) {
    constexpr int fps = 15;
    constexpr int frames = int((fro::intro + .4 + fro::revolution) * fps + .5);
    bool roses = argc == 2 && std::string(argv[1]) == "--roses";
    fro::Bouquet bouquet(roses ? fro::Arrangement::Roses : fro::Arrangement::Lilies);
    for (int i = 0; i < frames; ++i) {
        constexpr int size = fro::width * fro::height;
        if (std::fwrite(bouquet.draw(double(i) / fps), 4, size, stdout) != size)
            return 1;
    }
}
#endif
