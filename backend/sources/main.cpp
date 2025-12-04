#include <fstream>
#include <nlohmann/json.hpp>
#include "../headers/app.hpp"

using namespace std;
using json = nlohmann::json;

auto readConfig(string const& fileName) {
    fstream confFile{fileName};

    if (not confFile.is_open()) {
        throw Runtime{"failed open '%s'", fileName};
    }

    try {
        return json::parse(confFile);
    } catch (json::parse_error const& e) {
        throw Runtime{"failed parse '%s'", fileName};
    }
}


int main(int argc, char** argv)
try {
    auto config = readConfig("config_default.json");

    if (argc > 1) {
        try {
            auto customConfig = readConfig(argv[1]);
            config.merge_patch(customConfig.at("backend"));
        } catch (exception const& e) {
            log("%s, used default configuration", e.what());
        }
    }

    App::app().config(config);
    App::app().run();

} catch (exception const& e) {
    log("fatal error: %s", e.what());
} catch (...) {
    log("fatal error");
}