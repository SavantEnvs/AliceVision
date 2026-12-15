// Fuzz the feature-match file reader (matching::LoadMatchFile, the text .txt format written by
// featureMatching and read back by the SfM steps), then the match filters run on what it loaded.
#include "fuzz_common.hpp"
#include <aliceVision/matching/io.hpp>

using namespace aliceVision;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    avfuzz::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string path = avfuzz::scratchPath(".matches.txt");
    if (!avfuzz::writeFile(path, data, size))
        return 0;
    try
    {
        matching::PairwiseMatches matches;
        if (matching::LoadMatchFile(matches, path))
        {
            matching::filterTopMatches(matches, 10, 1);
        }
    }
    catch (const std::exception&)
    {
    }
    std::remove(path.c_str());
    return 0;
}
