#include "interface.h"
#include "data.h"
#include <filesystem>
int main()
{   // find the project folder
    namespace fs = std::filesystem;
    fs::path folder = fs::current_path();
    for (int i = 0; i < 6; ++i)
    { if (fs::exists(folder / "data" / "routes.txt"))
        { fs::current_path(folder);
            break;
        }
        if (!folder.has_parent_path() || folder.parent_path() == folder)
            break;
        folder = folder.parent_path();
    }
    loadAllData();      // Load routes, users, bookings and seat maps.
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 4;   // Anti-aliasing keeps the rounded panels and the conductor smooth.
    sf::RenderWindow screen(
        sf::VideoMode({ 1700, 880 }),
        "Galaxy Express",
        sf::Style::Titlebar | sf::Style::Close,
        sf::State::Windowed,
        settings);
    screen.setFramerateLimit(60);
    sf::Font font;
    if (!font.openFromFile("assets/fonts/segoeui.ttf"))
        return -1;
    while (screen.isOpen())
    { handleWindowEvents(screen);
        screen.clear(sf::Color(25, 25, 65));
        drawCurrentScreen(screen, font);
        screen.display();
    }
    // Save everything once more when the window is closed.
    saveAllData();
    return 0;
}