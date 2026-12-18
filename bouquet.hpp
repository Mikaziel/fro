#pragma once
#include <cstdint>
#include <memory>

namespace fro {
constexpr int width = 1320, height = 1664;
constexpr double intro = 4.8, revolution = 14.0;

enum class Arrangement { Lilies, Roses };

// Buffer BGRA, de cima para baixo. A janela apenas apresenta os quadros.
class Bouquet {
    struct Scene;
    std::unique_ptr<Scene> scene;
public:
    explicit Bouquet(Arrangement kind=Arrangement::Lilies);
    ~Bouquet();
    const std::uint32_t* draw(double seconds);
};
}
