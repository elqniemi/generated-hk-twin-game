// Windows packaging adapter. Keep the same game, options and renderer as Linux.
#define SDL_MAIN_HANDLED
#define NOMINMAX
#include <cmath>
// MinGW's global atan2 can promote two floats to double inside glm::clamp.
using std::atan2;
#define main harbourMain
#include "../../src/main.cpp"
#undef main
#include <windows.h>

// Reader copies these types directly out of the little-endian world packs.
static_assert(sizeof(int) == 4 && sizeof(vec3) == 12 && sizeof(Pack::Dir) == 16);

int main(int argc, char **argv) {
    // A shortcut or a shell may have a completely unrelated working directory.
    // Use wide paths so a non-ASCII Windows profile name also works.
    wchar_t path[32768];
    const DWORD n = GetModuleFileNameW(nullptr, path, std::size(path));
    try {
        if (!n || n >= std::size(path) || !SetCurrentDirectoryW(
                std::filesystem::path(path).parent_path().c_str()))
            throw std::runtime_error("Could not open the game folder.");
        SDL_SetMainReady();
        return run(argc, argv);
    } catch (const std::exception &error) {
        const std::string message = std::string("Harbour failed to start. ") + error.what();
        std::cerr << message << std::endl;
        // Don't block scripted captures or benchmarks with a modal dialog.
        if (argc == 1) {
            const auto body = std::filesystem::u8path(message).wstring();
            MessageBoxW(nullptr, body.c_str(), L"Harbour", MB_OK | MB_ICONERROR);
        }
        return 1;
    }
}
