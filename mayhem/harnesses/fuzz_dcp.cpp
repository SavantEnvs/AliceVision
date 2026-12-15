// Fuzz the DNG Camera Profile reader (image::DCPProfile::Load: AliceVision's own TIFF/IFD tag reader for
// .dcp files), then the matrix getters and the colour transform that image loading applies
// with a DCP profile (DCPProfile::applyLinear: illuminant interpolation, colour/forward matrices).
#include "fuzz_common.hpp"
#include <aliceVision/image/dcp.hpp>
#include <vector>

using namespace aliceVision;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    avfuzz::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string path = avfuzz::scratchPath(".dcp");
    if (!avfuzz::writeFile(path, data, size))
        return 0;
    try
    {
        image::DCPProfile dcp;
        dcp.Load(path);
        std::vector<image::DCPProfile::Matrix> m;
        dcp.getMatrices("color", m);
        dcp.getMatrices("forward", m);
        std::vector<std::string> s;
        dcp.getMatricesAsStrings("color", s);
        // What image::readImage does with a DCP profile (io.cpp): applyLinear on the decoded buffer,
        // for raw and non-raw sources, with the full profile and with the colour matrix only.
        static const image::DCPProfile::Triple neutrals[] = {{1.0, 1.0, 1.0}, {0.5, 1.0, 0.7}};
        for (const auto& neutral : neutrals)
            for (int mode = 0; mode < 4; ++mode)
            {
                OIIO::ImageBuf buf(OIIO::ImageSpec(2, 2, 3, OIIO::TypeDesc::FLOAT));
                static const float px[] = {0.f, 0.f, 0.f, 0.18f, 0.18f, 0.18f, 1.f, 0.5f, 0.25f, 0.9f, 0.01f, 0.6f};
                buf.set_pixels(buf.roi(), OIIO::TypeDesc::FLOAT, px);
                double cct = mode == 0 ? 0.0 : 5000.0;
                dcp.applyLinear(buf, neutral, cct, mode & 1, mode & 2);
            }
    }
    catch (const std::exception&)
    {
    }
    std::remove(path.c_str());
    return 0;
}
