// Fuzz the camera sensor database parser (sensorDB::parseDatabase) and the brand/model lookup
// (sensorDB::getInfo) that cameraInit runs on every image against that database.
#include "fuzz_common.hpp"
#include <aliceVision/sensorDB/parseDatabase.hpp>
#include <vector>

using namespace aliceVision::sensorDB;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    avfuzz::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string path = avfuzz::scratchPath(".db");
    if (!avfuzz::writeFile(path, data, size))
        return 0;
    std::vector<Datasheet> db;
    bool parsed = false;
    try
    {
        // A malformed sensor width makes parseDatabase throw (std::stod): a rejected input.
        parsed = parseDatabase(path, db);
    }
    catch (const std::exception&)
    {
        parsed = false;
    }
    if (parsed && !db.empty())
    {
        Datasheet out;
        // Look up the first and the last entry by their own names, plus names derived from them
        // (prefix/suffix variants exercise the fuzzy brand/model matching in Datasheet::operator==).
        const Datasheet& first = db.front();
        const Datasheet& last = db.back();
        getInfo(first._brand, first._model, db, out);
        getInfo(last._brand, last._model, db, out);
        getInfo(first._brand, last._model, db, out);
        getInfo(first._brand + " " + last._model, first._model.substr(0, first._model.size() / 2), db, out);
        getInfo("", "", db, out);
    }
    std::remove(path.c_str());
    return 0;
}
