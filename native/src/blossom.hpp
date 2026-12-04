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
    #ifdef BLOSSOM_NATIVE_TESTS
    friend int RunNativeTests();
    #endif
    struct Impl;
    std::unique_ptr<Impl> p;
};
void LoadFonts();
#ifdef BLOSSOM_NATIVE_TESTS
int RunNativeTests();
#endif
}
