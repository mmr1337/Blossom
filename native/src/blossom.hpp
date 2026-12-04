#pragma once
#include <memory>
#include <vector>
namespace blossom {
struct SurfaceRegion { int x,y,w,h; bool operator==(const SurfaceRegion& o) const {return x==o.x&&y==o.y&&w==o.w&&h==o.h;} };
class Interface {
public:
    Interface();
    ~Interface();
    Interface(const Interface&) = delete;
    Interface& operator=(const Interface&) = delete;
    void Draw();
    const std::vector<SurfaceRegion>& Regions() const;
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
