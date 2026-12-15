// Fuzz the HDR camera response curve reader (hdr::rgbCurve::read, the CSV written by
// LdrToHdrCalibration and read back by LdrToHdrMerge), then the curve evaluation and transforms.
#include "fuzz_common.hpp"
#include <aliceVision/hdr/rgbCurve.hpp>

using namespace aliceVision;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    avfuzz::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string path = avfuzz::scratchPath(".csv");
    if (!avfuzz::writeFile(path, data, size))
        return 0;
    try
    {
        hdr::rgbCurve curve(0);
        curve.read(path);
        if (curve.getSize() > 0)
        {
            for (float s : {0.f, 0.25f, 0.5f, 1.f})
                for (std::size_t c = 0; c < curve.getNbChannels(); ++c)
                    (void)curve(s, c);
            curve.normalize();
            curve.inverseAllValues();
        }
    }
    catch (const std::exception&)
    {
    }
    std::remove(path.c_str());
    return 0;
}
