// Fuzz aliceVision_cameraInit's intrinsic initialization on a .sfm scene, the path the tool takes
// with --input <file.sfm> (src/software/pipeline/main_cameraInit.cpp): sfmDataIO::loadJSON of the
// views/intrinsics/extrinsics, the rig and frame-number parsing of the image paths
// (sfmDataIO::extractNumberFromFileStem, viewIO.cpp), then cameraInit::IntrinsicInitializer::initialize
// per view (make/model/focal/sensor/serial/distortion resolution from the image metadata against the
// sensor database: the successor of sfmDataIO::getViewIntrinsic) and insertIntrinsics.
//
// State kept across inputs, read-only: the sensor database, parsed once from upstream's own
// imagedb/data/root/share/aliceVision/cameraSensors.db. Not exercised here: bootstrapView (with
// incompleteViews it opens the image paths named by the input) and the LCP database (it caches the
// profiles it has parsed, so results would depend on earlier inputs; fuzz_lcp covers the LCP reader).
#include "fuzz_common.hpp"
#include <aliceVision/cameraInit/IntrinsicInitializer.hpp>
#include <aliceVision/sensorDB/parseDatabase.hpp>
#include <aliceVision/sfmData/SfMData.hpp>
#include <aliceVision/sfmDataIO/jsonIO.hpp>
#include <aliceVision/sfmDataIO/viewIO.hpp>
#include <filesystem>
#include <vector>

using namespace aliceVision;
namespace fs = std::filesystem;

static std::vector<sensorDB::Datasheet> g_sensorDb;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    avfuzz::quietLogs();
    // build.sh compiles this file by absolute path, so __FILE__ locates the source tree.
    const fs::path db = fs::path(__FILE__).parent_path() / "../../imagedb/data/root/share/aliceVision/cameraSensors.db";
    if (!sensorDB::parseDatabase(db.string(), g_sensorDb) || g_sensorDb.empty())
    {
        std::fprintf(stderr, "fuzz_camerainit: cannot read the sensor database %s\n", db.c_str());
        std::abort();
    }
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
        using sfmDataIO::ESfMData;
        if (sfmDataIO::loadJSON(sfm, path, ESfMData(ESfMData::VIEWS | ESfMData::INTRINSICS | ESfMData::EXTRINSICS)) && !sfm.getViews().empty())
        {
            cameraInit::Databases dbs;
            dbs.sensors = &g_sensorDb;
            const cameraInit::IntrinsicInitializer initializer(cameraInit::Options(), dbs);

            std::vector<const sfmData::View*> views;
            std::vector<cameraInit::IntrinsicResult> results;
            for (auto& [id, viewPtr] : sfm.getViews())
            {
                sfmData::View& view = *viewPtr;
                const fs::path imagePath(view.getImage().getImagePath());
                IndexT number;
                std::string prefix, suffix;
                (void)sfmDataIO::extractNumberFromFileStem(imagePath.parent_path().stem().string(), number, prefix, suffix);
                if (sfmDataIO::extractNumberFromFileStem(imagePath.stem().string(), number, prefix, suffix))
                    view.setFrameId(number);
                results.push_back(initializer.initialize(view, sfm));
                views.push_back(&view);
            }
            cameraInit::IntrinsicInitializer::insertIntrinsics(sfm, views, results);
            (void)sfm.getMedianCameraExposureSetting();
        }
    }
    catch (const std::exception&)
    {
    }
    std::remove(path.c_str());
    return 0;
}
