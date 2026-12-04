#pragma once
#include <memory>
namespace blossom {
class Interface {
public:
    Interface();
    ~Interface();
    Interface(const Interface&) = delete;
    Interface& operator=(const Interface&) = delete;
    void Draw();
private:
    struct Impl;
    std::unique_ptr<Impl> p;
};
void LoadFonts();
}
