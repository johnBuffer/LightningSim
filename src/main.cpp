#include <filesystem>
#include "peztool/app.hpp"
#include "application.hpp"


int main(int const, char* const argv[])
{
    // Set the working directory (might not be necessary)
    auto const exe_path = argv[0];
    auto const containing_folder = std::filesystem::path{exe_path}.parent_path();
    std::filesystem::current_path(containing_folder);

    // Create the application
    pez::App app("Lightning", "conf.txt");
    // Spin the application until exit requested
    app.registerLoop<LightningSim>();

    return 0;
}
