// Fuzz the SfM scene loader (sfmDataIO::load on a .sfm JSON file: views, intrinsics and their
// distortion models, rigs, poses, landmarks), then what the pipeline reads from a loaded scene:
// per-view exposure settings and the median exposure (SfMData::getMedianCameraExposureSetting,
// fixed upstream in cbde3964f1) and the frame-number parsing of image file names
// (sfmDataIO::extractNumberFromFileStem, viewIO.cpp).
#include "fuzz_common.hpp"
#include <aliceVision/sfmData/SfMData.hpp>
#include <aliceVision/sfmDataIO/sfmDataIO.hpp>
#include <aliceVision/sfmDataIO/viewIO.hpp>
#include <filesystem>

using namespace aliceVision;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    avfuzz::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string path = avfuzz::scratchPath(".sfm");
    if (!avfuzz::writeFile(path, data, size))
        return 0;
    try
    {
        sfmData::SfMData sfm;
        if (sfmDataIO::load(sfm, path, sfmDataIO::ESfMData::ALL))
        {
            for (const auto& [id, view] : sfm.getViews())
            {
                const sfmData::ImageInfo& img = view->getImage();
                (void)img.getCameraExposureSetting();
                (void)img.getEv();
                IndexT number;
                std::string prefix, suffix;
                sfmDataIO::extractNumberFromFileStem(std::filesystem::path(img.getImagePath()).stem().string(), number, prefix, suffix);
            }
            (void)sfm.getMedianCameraExposureSetting();
            (void)sfm.getValidViews();
        }
    }
    catch (const std::exception&)
    {
    }
    std::remove(path.c_str());
    return 0;
}
