#include "mod/Config.h"

#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <output_dir>\n";
        return 1;
    }

    std::string output_dir = argv[1];
    std::error_code ec;
    std::filesystem::create_directories(output_dir, ec);
    if (ec) {
        std::cerr << "Failed to create output directory: " << ec.message() << "\n";
        return 1;
    }

    nlohmann::json default_config = privatehome::makeDefaultConfigJson();
    std::ofstream config_file(output_dir + "/config.json");
    config_file << default_config.dump(2) << "\n";
    config_file.close();

    nlohmann::json schema = privatehome::makeConfigSchemaJson();
    std::ofstream schema_file(output_dir + "/config.schema.json");
    schema_file << schema.dump(2) << "\n";
    schema_file.close();

    std::cout << "Generated config files in " << output_dir << "\n";
    return 0;
}