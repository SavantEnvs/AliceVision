// Fuzz the Adobe Lens Correction Profile reader (LCPinfo::load, expat-driven XML handlers), both
// full and "common header only" parsing, then the distortion / vignetting / chromatic aberration
// interpolation over the parsed lens models, as cameraInit uses them.
#include "fuzz_common.hpp"
#include <aliceVision/lensCorrectionProfile/lcp.hpp>
#include <vector>

using namespace aliceVision;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    avfuzz::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string path = avfuzz::scratchPath(".lcp");
    if (!avfuzz::writeFile(path, data, size))
        return 0;
    try
    {
        LCPinfo header;
        header.load(path, false);

        LCPinfo lcp;
        lcp.load(path, true);
        if (!lcp.isEmpty())
        {
            static const float focals[] = {0.f, 8.f, 24.f, 50.f, 1000.f};
            static const float other[] = {0.f, 1.4f, 5.6f, 100.f};
            for (float f : focals)
                for (float o : other)
                {
                    LensParam d, v, c;
                    lcp.getDistortionParams(f, o, d);
                    lcp.getVignettingParams(f, o, v);
                    lcp.getChromaticParams(f, o, c);
                }
        }
    }
    catch (const std::exception&)
    {
    }
    std::remove(path.c_str());
    return 0;
}
