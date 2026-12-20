#include "interface.h"
#include "accounts.h"
#include "booking.h"
#include "constants.h"
#include "data.h"
#include "structures.h"
#include "utilities.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <initializer_list>
#include <random>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>

namespace
{   // PAINTED BACKGROUND ASSETS
    sf::Texture backgroundTextures[1];
    sf::Texture homeHeroTexture;
    sf::Texture busVignetteTexture;
    bool artAssetsAttempted = false;
    bool artAssetsReady = false;
    bool loadArtAssets()
    {
        if (artAssetsAttempted)
            return artAssetsReady;

        artAssetsAttempted = true;
        const char* paths[1] = { "assets/backgrounds/home_space.jpeg" };
        bool allLoaded = true;
        for (int i = 0; i < 1; ++i)
        {
            if (!backgroundTextures[i].loadFromFile(paths[i]))
                allLoaded = false;
            backgroundTextures[i].setSmooth(true);
        }

        if (!homeHeroTexture.loadFromFile("assets/backgrounds/home_hero.png"))
            allLoaded = false;
        homeHeroTexture.setSmooth(true);

        if (!busVignetteTexture.loadFromFile("assets/backgrounds/bus_vignette.png"))
            allLoaded = false;
        busVignetteTexture.setSmooth(true);

        artAssetsReady = allLoaded;
        return artAssetsReady;
    }
    const char* conductorFiles[9] =
    {
        "assets/conductors/conductor01.png",   // Home
        "assets/conductors/conductor02.png",   // Passenger Login
        "assets/conductors/conductor03.png",   // Registration
        "assets/conductors/conductor09.png",   // Route selection
        "assets/conductors/conductor05.png",   // Seat selection
        "assets/conductors/conductor06.png",   // Ticket
        "assets/conductors/conductor08.png",   // My Bookings
        "assets/conductors/conductor04.png",   // Admin Login
        "assets/conductors/conductor07.png"    // Admin Dashboard
    };
    sf::Texture conductorTextures[9];
    bool conductorLoaded[9] = {};
    bool conductorTried = false;
    void loadConductorImages()
    {
        if (conductorTried)
            return;
        conductorTried = true;
        for (int i = 0; i < 9; ++i)
        {
            conductorLoaded[i] = conductorTextures[i].loadFromFile(conductorFiles[i]);
            conductorTextures[i].setSmooth(true);
        }
    }
    enum class ScreenState
    {
        Home,
        PassengerLogin,
        PassengerRegistration,
        RouteSelection,
        SeatSelection,
        Ticket,
        MyBookings,
        AdminLogin,
        AdminDashboard
    };
    enum class InputField
    {
        None,
        LoginUsername,
        LoginPassword,
        RegisterName,
        RegisterUsername,
        RegisterPassword,
        RegisterAge,
        AdminUsername,
        AdminPassword,
        EditDestination,
        EditTime,
        EditBus,
        EditDistance,
        EditRate,
        BookingSearch
    };
    enum class AdminSection
    {
        RouteOverview,
        ManageRoutes,
        ViewBookings,
        Reports,
        Settings
    };
    struct Rect
    {
        float x;
        float y;
        float width;
        float height;
    };
    // Decorative text for each destination (by route ID 1..5).
    struct RouteTheme
    {
        const char* theme;
        const char* description;
    };

    const RouteTheme routeThemes[5] =
    {
        { "WESTERN", "A golden frontier beneath twin suns" },
        { "FANTASY", "A kingdom floating among the clouds" },
        { "NINJA", "A quiet valley of ancient temples" },
        { "DINOSAUR", "A green world from another age" },
        { "COSMIC", "A silver destination among the stars" }
    };
    namespace pal
    {
        const sf::Color night(8, 12, 40);
        const sf::Color glass(13, 20, 58, 222);
        const sf::Color glassSoft(26, 38, 92, 205);
        const sf::Color gold(224, 186, 108);
        const sf::Color goldBright(255, 224, 160);
        const sf::Color goldDeep(184, 138, 62);
        const sf::Color cream(247, 240, 228);
        const sf::Color mist(168, 178, 218);
        const sf::Color ink(34, 30, 62);
        const sf::Color teal(98, 208, 180);
        const sf::Color rose(236, 132, 154);
        const sf::Color sky(120, 170, 238);
        const sf::Color alert(255, 160, 160);
    }

    const float kPi = 3.14159265f;

    // Passengers younger than this count as children (rows 1 and 2 rule).
    const int childAgeLimit = 12;

    ScreenState currentScreen = ScreenState::Home;
    int bookingScrollOffset = 0;
    InputField activeField = InputField::None;
    AdminSection adminSection = AdminSection::RouteOverview;

    // Text typed into the forms.
    std::string loginUsername;
    std::string loginPassword;
    std::string registerName;
    std::string registerUsername;
    std::string registerPassword;
    std::string registerAge;
    std::string registerGender = "Female";
    std::string passengerCategory = "Student";
    std::string adminUsername;
    std::string adminPassword;
    std::string bookingSearch;

    // Admin route form (add / edit).
    std::string editDestination;
    std::string editTime;
    std::string editBus;
    std::string editDistance;
    std::string editRate;
    bool routeFormOpen = false;
    int routeFormIndex = -1;          // index in routes[], or -1 for a new route

    std::string statusMessage;
    std::string ticketActionMessage;

    // Who is logged in, and the choices that decide the fare and seat rules.
    int currentUserId = -1;
    std::string currentUserName;
    bool isStudent = false;
    bool isWomanOrChild = false;

    // Current booking in progress.
    int selectedRoute = 0;            // index in routes[]
    bool selectedSeats[10][4] = {};
    int selectedSeatCount = 0;
    int viewedBooking = -1;           // index in bookings[] shown on the ticket
    int pendingCancelTicket = -1;     // ticket waiting for a second click

    // Animation clock and mouse position (refreshed every frame).
    sf::Clock appClock;
    sf::Vector2f mousePos{ -1.f, -1.f };

    float now()
    {
        return appClock.getElapsedTime().asSeconds();
    }

    bool contains(float px, float py, Rect area)
    {
        return px >= area.x && px <= area.x + area.width &&
            py >= area.y && py <= area.y + area.height;
    }

    bool hovered(Rect area)
    {
        return contains(mousePos.x, mousePos.y, area);
    }

    sf::Color withAlpha(sf::Color c, std::uint8_t a)
    {
        c.a = a;
        return c;
    }

    sf::Color mix(sf::Color a, sf::Color b, float t)
    {
        auto m = [t](std::uint8_t x, std::uint8_t y)
        {
            return static_cast<std::uint8_t>(x + (y - x) * t);
        };
        return sf::Color(m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a));
    }
    // Rounded rectangle as a convex polygon.
    sf::ConvexShape makeRoundedShape(
        Rect area,
        float radius,
        sf::Color fill,
        sf::Color outline,
        float outlineThickness
    )
    {
        radius = std::max(0.5f, std::min(radius,
            std::min(area.width, area.height) / 2.f));

        const int segmentsPerCorner = 9;
        const int totalPoints = segmentsPerCorner * 4;
        sf::ConvexShape shape;
        shape.setPointCount(totalPoints);

        const float centers[4][2] =
        {
            { area.x + area.width - radius, area.y + radius },
            { area.x + area.width - radius, area.y + area.height - radius },
            { area.x + radius, area.y + area.height - radius },
            { area.x + radius, area.y + radius }
        };
        const float startAngles[4] = { -90.f, 0.f, 90.f, 180.f };

        int pointIndex = 0;
        for (int corner = 0; corner < 4; ++corner)
        {
            for (int step = 0; step < segmentsPerCorner; ++step)
            {
                float angle = (startAngles[corner] +
                    90.f * step / (segmentsPerCorner - 1)) * kPi / 180.f;
                float px = centers[corner][0] + radius * std::cos(angle);
                float py = centers[corner][1] + radius * std::sin(angle);
                shape.setPoint(pointIndex++, { px, py });
            }
        }

        shape.setFillColor(fill);
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(outlineThickness);
        return shape;
    }

    void drawRounded(
        sf::RenderWindow& screen,
        Rect area,
        float radius,
        sf::Color fill,
        sf::Color outline = sf::Color::Transparent,
        float thickness = 0.f
    )
    {
        screen.draw(makeRoundedShape(area, radius, fill, outline, thickness));
    }

    void drawCircle(
        sf::RenderWindow& screen,
        float cx, float cy, float radius,
        sf::Color fill,
        sf::Color outline = sf::Color::Transparent,
        float thickness = 0.f,
        float scaleX = 1.f,
        float scaleY = 1.f
    )
    {
        if (radius <= 0.f)
            return;
        sf::CircleShape circle(radius, radius > 30.f ? 64 : 32);
        circle.setOrigin({ radius, radius });
        circle.setPosition({ cx, cy });
        circle.setScale({ scaleX, scaleY });
        circle.setFillColor(fill);
        circle.setOutlineColor(outline);
        circle.setOutlineThickness(thickness);
        screen.draw(circle);
    }

    // Convex polygons only.
    void drawPolygon(
        sf::RenderWindow& screen,
        const std::vector<sf::Vector2f>& points,
        sf::Color fill,
        sf::Color outline = sf::Color::Transparent,
        float thickness = 0.f
    )
    {
        sf::ConvexShape shape;
        shape.setPointCount(points.size());
        for (std::size_t i = 0; i < points.size(); ++i)
            shape.setPoint(i, points[i]);
        shape.setFillColor(fill);
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(thickness);
        screen.draw(shape);
    }

    void drawThickLine(
        sf::RenderWindow& screen,
        sf::Vector2f a,
        sf::Vector2f b,
        float thickness,
        sf::Color color
    )
    {
        float dx = b.x - a.x;
        float dy = b.y - a.y;
        float length = std::sqrt(dx * dx + dy * dy);
        if (length < 0.001f)
            return;
        float nx = -dy / length * thickness / 2.f;
        float ny = dx / length * thickness / 2.f;
        drawPolygon(screen,
            { { a.x + nx, a.y + ny }, { b.x + nx, b.y + ny },
              { b.x - nx, b.y - ny }, { a.x - nx, a.y - ny } },
            color);
    }

    // Star-shaped polygons (stars, sparkles) drawn as a fan from the centre.
    void drawStar(
        sf::RenderWindow& screen,
        float cx, float cy,
        float outer, float inner,
        int points,
        float rotationDegrees,
        sf::Color color
    )
    {
        sf::VertexArray fan(sf::PrimitiveType::TriangleFan);
        fan.append(sf::Vertex{ { cx, cy }, color });
        for (int i = 0; i <= points * 2; ++i)
        {
            float r = (i % 2 == 0) ? outer : inner;
            float angle = rotationDegrees * kPi / 180.f +
                i * kPi / points - kPi / 2.f;
            fan.append(sf::Vertex{
                { cx + r * std::cos(angle), cy + r * std::sin(angle) }, color });
        }
        screen.draw(fan);
    }

    void drawGradient(
        sf::RenderWindow& screen,
        Rect area,
        sf::Color top,
        sf::Color bottom
    )
    {
        sf::VertexArray strip(sf::PrimitiveType::TriangleStrip);
        strip.append(sf::Vertex{ { area.x, area.y }, top });
        strip.append(sf::Vertex{ { area.x + area.width, area.y }, top });
        strip.append(sf::Vertex{ { area.x, area.y + area.height }, bottom });
        strip.append(sf::Vertex{ { area.x + area.width, area.y + area.height }, bottom });
        screen.draw(strip);
    }

    void drawGradientH(
        sf::RenderWindow& screen,
        Rect area,
        sf::Color left,
        sf::Color right
    )
    {
        sf::VertexArray strip(sf::PrimitiveType::TriangleStrip);
        strip.append(sf::Vertex{ { area.x, area.y }, left });
        strip.append(sf::Vertex{ { area.x, area.y + area.height }, left });
        strip.append(sf::Vertex{ { area.x + area.width, area.y }, right });
        strip.append(sf::Vertex{ { area.x + area.width, area.y + area.height }, right });
        screen.draw(strip);
    }

    void drawSoftShadow(
        sf::RenderWindow& screen,
        Rect area,
        float radius,
        int layers = 4,
        float spread = 6.f,
        std::uint8_t alpha = 26
    )
    {
        (void)layers; (void)spread; (void)alpha;
        drawRounded(screen, { area.x + 6.f, area.y + 7.f, area.width, area.height },
            radius, sf::Color(3, 6, 26, 110));
    }
    sf::Text makeText(
        const sf::Font& font,
        const std::string& value,
        unsigned int size,
        sf::Color color,
        bool bold = false,
        float spacing = 1.f
    )
    {
        sf::Text text(font, value, size);
        text.setFillColor(color);
        if (bold)
            text.setStyle(sf::Text::Bold);
        text.setLetterSpacing(spacing);
        return text;
    }

    float textWidth(
        const sf::Font& font,
        const std::string& value,
        unsigned int size,
        bool bold = false,
        float spacing = 1.f
    )
    {
        sf::FloatRect b = makeText(font, value, size, sf::Color::White,
            bold, spacing).getLocalBounds();
        return b.position.x + b.size.x;
    }

    // y is the top of the line box.
    void drawText(
        sf::RenderWindow& screen,
        const sf::Font& font,
        const std::string& value,
        float x,
        float y,
        unsigned int size,
        sf::Color color = pal::cream,
        bool bold = false,
        float spacing = 1.f
    )
    {
        sf::Text text = makeText(font, value, size, color, bold, spacing);
        text.setPosition({ x, y });
        screen.draw(text);
    }

    // Left aligned, vertically centred on midY.
    void drawTextMid(
        sf::RenderWindow& screen,
        const sf::Font& font,
        const std::string& value,
        float x,
        float midY,
        unsigned int size,
        sf::Color color = pal::cream,
        bool bold = false,
        float spacing = 1.f
    )
    {
        sf::Text text = makeText(font, value, size, color, bold, spacing);
        text.setOrigin({ 0.f, size * 0.66f });
        text.setPosition({ x, midY });
        screen.draw(text);
    }

    void drawCenteredText(
        sf::RenderWindow& screen,
        const sf::Font& font,
        const std::string& value,
        Rect area,
        unsigned int size,
        sf::Color color = pal::cream,
        bool bold = false,
        float spacing = 1.f
    )
    {
        sf::Text text = makeText(font, value, size, color, bold, spacing);
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin({ bounds.position.x + bounds.size.x / 2.f, size * 0.66f });
        text.setPosition({ area.x + area.width / 2.f, area.y + area.height / 2.f });
        screen.draw(text);
    }

    // Large headline with a soft drop shadow.
    void drawTitle(
        sf::RenderWindow& screen,
        const sf::Font& font,
        const std::string& value,
        Rect area,
        unsigned int size,
        sf::Color color = pal::goldBright
    )
    {
        drawCenteredText(screen, font, value, area, size, color, true);
    }

    void drawCaption(
        sf::RenderWindow& screen,
        const sf::Font& font,
        const std::string& value,
        float x,
        float midY,
        sf::Color color = pal::gold
    )
    {
        drawTextMid(screen, font, value, x, midY, 13, color, true, 1.2f);
    }

    std::vector<std::string> wrapLines(
        const sf::Font& font,
        const std::string& value,
        unsigned int size,
        float maxWidth,
        bool bold = false
    )
    {
        std::vector<std::string> lines;
        std::istringstream words(value);
        std::string word;
        std::string line;
        while (words >> word)
        {
            std::string candidate = line.empty() ? word : line + " " + word;
            if (!line.empty() && textWidth(font, candidate, size, bold) > maxWidth)
            {
                lines.push_back(line);
                line = word;
            }
            else
                line = candidate;
        }
        if (!line.empty())
            lines.push_back(line);
        if (lines.empty())
            lines.push_back("");
        return lines;
    }
    void drawGlassPanel(
        sf::RenderWindow& screen,
        Rect area,
        float radius = 24.f,
        sf::Color fill = pal::glass,
        sf::Color border = pal::gold
    )
    {
        drawSoftShadow(screen, area, radius);
        drawRounded(screen, area, radius, fill, withAlpha(border, 235), 2.f);

    }

    void drawDivider(sf::RenderWindow& screen, float cx, float y, float halfWidth)
    {
        drawRounded(screen, { cx - halfWidth, y, halfWidth * 2.f, 1.5f }, 0.7f,
            withAlpha(pal::gold, 110));
    }

    enum class ButtonStyle { Primary, Secondary, Accent, Success, Danger, Nav };
    enum class Glyph { None, Next, Back };

    struct ButtonColors
    {
        sf::Color fill;
        sf::Color hoverFill;
        sf::Color border;
        sf::Color text;
    };

    ButtonColors colorsFor(ButtonStyle style, bool active)
    {
        if (style == ButtonStyle::Nav)
            style = active ? ButtonStyle::Primary : ButtonStyle::Secondary;

        switch (style)
        {
        case ButtonStyle::Primary:
            return { sf::Color(236, 196, 116), sf::Color(250, 216, 146),
                     sf::Color(255, 236, 190), pal::ink };
        case ButtonStyle::Accent:
            return { sf::Color(84, 130, 214), sf::Color(104, 150, 232),
                     sf::Color(170, 202, 250), sf::Color::White };
        case ButtonStyle::Success:
            return { sf::Color(78, 184, 158), sf::Color(98, 204, 178),
                     sf::Color(176, 238, 220), sf::Color(10, 36, 44) };
        case ButtonStyle::Danger:
            return { sf::Color(196, 92, 122), sf::Color(214, 112, 142),
                     sf::Color(248, 176, 196), sf::Color::White };
        case ButtonStyle::Secondary:
        default:
            return { sf::Color(26, 38, 92, 235), sf::Color(42, 58, 128, 245),
                     sf::Color(196, 164, 104, 210), pal::cream };
        }
    }

    void drawChevron(sf::RenderWindow& screen, float x, float cy, bool pointRight,
        sf::Color color)
    {
        float dir = pointRight ? 1.f : -1.f;
        drawThickLine(screen, { x - dir * 4.f, cy - 7.f }, { x + dir * 4.f, cy }, 2.8f, color);
        drawThickLine(screen, { x + dir * 4.f, cy }, { x - dir * 4.f, cy + 7.f }, 2.8f, color);
    }

    void drawButton(
        sf::RenderWindow& screen,
        const sf::Font& font,
        const std::string& label,
        Rect area,
        ButtonStyle style,
        Glyph glyph = Glyph::None,
        bool active = false,
        unsigned int size = 19
    )
    {
        const bool hover = hovered(area);
        const ButtonColors c = colorsFor(style, active);
        const float radius = std::min(area.height * 0.25f, 14.f);

        drawRounded(screen, { area.x, area.y + 4.f, area.width, area.height },
            radius, mix(c.fill, sf::Color(0, 0, 10), 0.55f));
        drawRounded(screen, area, radius, hover ? c.hoverFill : c.fill, c.border, 1.5f);

        const float cy = area.y + area.height / 2.f;
        const float tw = textWidth(font, label, size, true, 1.f);
        if (glyph == Glyph::None)
        {
            drawCenteredText(screen, font, label, area, size, c.text, true);
            return;
        }

        const float gap = 12.f;
        const float glyphWidth = 8.f;
        const float total = tw + gap + glyphWidth;
        float start = area.x + (area.width - total) / 2.f;
        if (glyph == Glyph::Next)
        {
            drawTextMid(screen, font, label, start, cy, size, c.text, true);
            drawChevron(screen, start + tw + gap + glyphWidth / 2.f, cy, true, c.text);
        }
        else
        {
            drawChevron(screen, start + glyphWidth / 2.f, cy, false, c.text);
            drawTextMid(screen, font, label, start + glyphWidth + gap, cy, size, c.text, true);
        }
    }

    void drawInput(
        sf::RenderWindow& screen,
        const sf::Font& font,
        const std::string& label,
        const std::string& value,
        Rect area,
        bool active,
        bool password = false,
        const std::string& placeholder = ""
    )
    {
        drawTextMid(screen, font, label, area.x + 4.f, area.y - 16.f, 15, pal::mist);

        drawRounded(screen, area, 8.f, sf::Color(7, 11, 38, 238),
            active ? pal::gold : sf::Color(84, 98, 164),
            active ? 2.f : 1.5f);

        const float cy = area.y + area.height / 2.f;
        float caretX = area.x + 18.f;

        if (value.empty())
        {
            drawTextMid(screen, font, placeholder, area.x + 18.f, cy, 18,
                sf::Color(112, 122, 164));
        }
        else if (password)
        {
            for (std::size_t i = 0; i < value.size(); ++i)
                drawCircle(screen, area.x + 24.f + i * 15.f, cy, 4.6f, pal::cream);
            caretX = area.x + 18.f + value.size() * 15.f + 2.f;
        }
        else
        {
            drawTextMid(screen, font, value, area.x + 18.f, cy, 18, pal::cream);
            caretX = area.x + 18.f + textWidth(font, value, 18) + 2.f;
        }

        if (active && std::fmod(now(), 1.1f) < 0.6f)
            drawThickLine(screen, { caretX, cy - 12.f }, { caretX, cy + 12.f },
                2.f, pal::goldBright);
    }
    void drawSpaceBackground(sf::RenderWindow& screen)
    {
        // Each screen has its own background image.
        static sf::Texture screenBackgrounds[9];
        static bool loaded[9] = {};
        static bool attempted = false;

        const char* paths[9] =
        {
            "assets/backgrounds/home_space.jpeg",
            "assets/backgrounds/login_portal.jpeg",
            "assets/backgrounds/registration_castle.png",
            "assets/backgrounds/route_planets.png",
            "assets/backgrounds/seat_nebula.png",
            "assets/backgrounds/ticket_clouds.png",
            "assets/backgrounds/bookings_stars.jpeg",
            "assets/backgrounds/admin_cockpit.png",
            "assets/backgrounds/admin_castle.png"
        };

        // Load all backgrounds only once.
        if (!attempted)
        {
            attempted = true;

            for (int i = 0; i < 9; ++i)
            {
                loaded[i] = screenBackgrounds[i].loadFromFile(paths[i]);
                screenBackgrounds[i].setSmooth(true);
            }
        }

        // Choose the correct image for the current screen.
        int index = 0;

        switch (currentScreen)
        {
        case ScreenState::Home:
            index = 0;
            break;

        case ScreenState::PassengerLogin:
            index = 1;
            break;

        case ScreenState::PassengerRegistration:
            index = 2;
            break;

        case ScreenState::RouteSelection:
            index = 3;
            break;

        case ScreenState::SeatSelection:
            index = 4;
            break;

        case ScreenState::Ticket:
            index = 5;
            break;

        case ScreenState::MyBookings:
            index = 6;
            break;

        case ScreenState::AdminLogin:
            index = 7;
            break;

        case ScreenState::AdminDashboard:
            index = 8;
            break;
        }

        // Display a fallback if the selected image cannot load.
        if (!loaded[index])
        {
            drawGradient(screen, { 0.f, 0.f, 1700.f, 880.f },
                sf::Color(14, 20, 64),
                sf::Color(38, 30, 96));
            return;
        }

        sf::Sprite background(screenBackgrounds[index]);

        const sf::Vector2u windowSize = screen.getSize();
        const sf::Vector2u textureSize =
            screenBackgrounds[index].getSize();

        background.setScale({
            static_cast<float>(windowSize.x) / textureSize.x,
            static_cast<float>(windowSize.y) / textureSize.y
            });

        screen.draw(background);

        // Slight dark overlay on non-home screens.
        if (currentScreen != ScreenState::Home)
        {
            drawGradient(screen, { 0.f, 0.f, 1700.f, 880.f },
                sf::Color(8, 12, 44, 55),
                sf::Color(8, 12, 44, 55));
        }
    }


    void drawBus(sf::RenderWindow& screen, float x, float y, float scale)
    {
        if (!loadArtAssets())
            return;

        // The ticket picture is drawn at a fixed width, whatever the file size.
        (void)scale;
        const float k = 467.f / busVignetteTexture.getSize().x;
        sf::Sprite bus(busVignetteTexture);
        bus.setPosition({ x, y });
        bus.setScale({ k, k });
        screen.draw(bus);

        sf::RectangleShape frame({ busVignetteTexture.getSize().x * k,
            busVignetteTexture.getSize().y * k });
        frame.setPosition({ x, y });
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineColor(withAlpha(pal::gold, 200));
        frame.setOutlineThickness(2.f);
        screen.draw(frame);
    }
    struct GuideSpot
    {
        bool show;
        float cx;           // horizontal centre of the figure
        float feetY;        // where his shoes touch the ground
        float scale;        // 1.0 = 600 px tall
        float bubbleX;
        float bubbleY;      // top edge, or bottom edge when bottomAnchored
        float bubbleW;
        bool bottomAnchored;
    };

    Rect bellHit{};
    Rect conductorHit{};
    bool guideVisible = false;
    float bellRingStart = -100.f;
    std::string speechOverride;
    float speechOverrideUntil = 0.f;
    std::string lastSpeechLine;
    float speechStart = 0.f;
    int quipIndex = 0;

    const char* const quips[6] =
    {
        "Tickets, please! Oh, it is only you. Welcome.",
        "The bell is brass, the stars are real. Give it a ring!",
        "Forty years on this line and the view never gets old.",
        "Mind the gap between the moons, traveller.",
        "Window seats go quickly. Choose wisely.",
        "Next stop: wherever you dream of going."
    };
    void showGuideMessage(const std::string& message)
    {
        speechOverride = message;
        speechOverrideUntil = now() + 4.5f;
    }

    GuideSpot guideSpotFor(ScreenState screen)
    {
        switch (screen)
        {
        case ScreenState::Home:
            return { true, 790.f, 840.f, 0.78f, 650.f, 373.f, 285.f, true };
        case ScreenState::PassengerLogin:
            return { true, 420.f, 810.f, 0.82f, 215.f, 335.f, 310.f, true };
        case ScreenState::PassengerRegistration:
            return { true, 385.f, 812.f, 0.82f, 180.f, 335.f, 310.f, true };
        case ScreenState::AdminLogin:
            return { true, 420.f, 810.f, 0.82f, 215.f, 335.f, 310.f, true };
        case ScreenState::RouteSelection:
        case ScreenState::SeatSelection:
            return { true, 150.f, 202.f, 0.30f, 262.f, 28.f, 300.f, false };
        case ScreenState::Ticket:
            return { true, 1548.f, 868.f, 0.50f, 1442.f, 560.f, 246.f, true };
        case ScreenState::MyBookings:
            return { true, 1500.f, 205.f, 0.30f, 1050.f, 40.f, 380.f, false };
        case ScreenState::AdminDashboard:
            return { true, 1535.f, 128.f, 0.21f, 1150.f, 18.f, 330.f, false };
        }
        return { false, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, false };
    }

    std::string defaultLine(ScreenState screen)
    {
        switch (screen)
        {
        case ScreenState::Home:
            return "Welcome aboard the Galaxy Express! Tickets, please.";
        case ScreenState::PassengerLogin:
            return "Show me your boarding pass, traveller.";
        case ScreenState::PassengerRegistration:
            return "New passenger? Let us get your boarding pass ready.";
        case ScreenState::RouteSelection:
            return "Pick a destination. The stars are waiting.";
        case ScreenState::SeatSelection:
            return "Choose up to four seats. Window views are the best.";
        case ScreenState::Ticket:
            return "All set! Ring the bell if you are ready to depart.";
        case ScreenState::MyBookings:
            return "Here are all of your journeys so far.";
        case ScreenState::AdminLogin:
            return "Stationmaster access only. Credentials, please.";
        case ScreenState::AdminDashboard:
            return "The station is running on time.";
        }
        return "";
    }

    // Design units: the figure is 600 tall, centred on x = 0.
    struct Fig
    {
        float ox;
        float top;
        float s;
    };

    sf::Vector2f figPoint(const Fig& f, float x, float y)
    {
        return { f.ox + x * f.s, f.top + y * f.s };
    }

    void figPoly(sf::RenderWindow& screen, const Fig& f,
        std::initializer_list<sf::Vector2f> pts, sf::Color color)
    {
        std::vector<sf::Vector2f> world;
        for (const sf::Vector2f& p : pts)
            world.push_back(figPoint(f, p.x, p.y));
        drawPolygon(screen, world, color);
    }

    void figCircle(sf::RenderWindow& screen, const Fig& f, float x, float y,
        float r, sf::Color color)
    {
        sf::Vector2f p = figPoint(f, x, y);
        drawCircle(screen, p.x, p.y, r * f.s, color);
    }

    void figEllipse(sf::RenderWindow& screen, const Fig& f, float x, float y,
        float rx, float ry, sf::Color color)
    {
        sf::Vector2f p = figPoint(f, x, y);
        drawCircle(screen, p.x, p.y, rx * f.s, color, sf::Color::Transparent,
            0.f, 1.f, ry / rx);
    }

    void figLine(sf::RenderWindow& screen, const Fig& f, float x1, float y1,
        float x2, float y2, float thick, sf::Color color)
    {
        drawThickLine(screen, figPoint(f, x1, y1), figPoint(f, x2, y2),
            std::max(1.4f, thick * f.s), color);
    }

    void figRect(sf::RenderWindow& screen, const Fig& f, float x, float y,
        float w, float h, float radius, sf::Color color)
    {
        drawRounded(screen,
            { f.ox + x * f.s, f.top + y * f.s, w * f.s, h * f.s },
            radius * f.s, color);
    }

    void drawConductor(
        sf::RenderWindow& screen,
        float cx,
        float feetY,
        float scale,
        float t,
        bool talking
    )
    {
        const float ringT = t - bellRingStart;
        const float bob = std::sin(t * 2.0f) * 2.6f * scale;
        const Fig f{ cx, feetY - 600.f * scale + bob, scale };

        const sf::Color coat(30, 44, 104);
        const sf::Color coatLight(46, 64, 138);
        const sf::Color gold = pal::gold;
        const sf::Color glove(250, 248, 244);
        const sf::Color skin(246, 214, 182);
        const sf::Color skinShade(228, 186, 152);
        const sf::Color dark(34, 26, 52);

        // Ground shadow stays put while he breathes.
        drawCircle(screen, cx, feetY - 2.f * scale, 120.f * scale,
            sf::Color(2, 4, 24, 110), sf::Color::Transparent, 0.f, 1.f, 0.12f);

        // Trousers and shoes.
        figRect(screen, f, -44, 430, 36, 160, 6, sf::Color(20, 28, 72));
        figRect(screen, f, 8, 430, 36, 160, 6, sf::Color(20, 28, 72));
        figRect(screen, f, -56, 572, 52, 28, 12, sf::Color(14, 14, 28));
        figRect(screen, f, 4, 572, 52, 28, 12, sf::Color(14, 14, 28));

        // Long coat with gold hem.
        figPoly(screen, f, { { -72, 215 }, { 72, 215 }, { 92, 320 }, { 110, 482 },
            { -110, 482 }, { -92, 320 } }, coat);
        figRect(screen, f, -108, 468, 216, 9, 2, gold);
        figLine(screen, f, 0, 330, 0, 470, 2, sf::Color(18, 28, 76));

        // Shirt, lapels, tie.
        figPoly(screen, f, { { -26, 216 }, { 26, 216 }, { 0, 332 } }, sf::Color(244, 240, 232));
        figPoly(screen, f, { { -72, 216 }, { -26, 216 }, { -2, 334 }, { -46, 334 } }, coatLight);
        figPoly(screen, f, { { 72, 216 }, { 26, 216 }, { 2, 334 }, { 46, 334 } }, coatLight);
        figLine(screen, f, -26, 217, -2, 332, 3, gold);
        figLine(screen, f, 26, 217, 2, 332, 3, gold);
        figPoly(screen, f, { { -6, 228 }, { 6, 228 }, { 10, 264 }, { 0, 296 }, { -10, 264 } },
            sf::Color(186, 56, 80));

        // Brass buttons.
        for (int i = 0; i < 4; ++i)
        {
            float by = 352.f + i * 31.f;
            figCircle(screen, f, -36, by, 6.5f, gold);
            figCircle(screen, f, 36, by, 6.5f, gold);
            figCircle(screen, f, -37.5f, by - 1.5f, 2.f, pal::goldBright);
            figCircle(screen, f, 34.5f, by - 1.5f, 2.f, pal::goldBright);
        }

        // Epaulettes.
        figRect(screen, f, -96, 205, 44, 13, 4, gold);
        figRect(screen, f, 52, 205, 44, 13, 4, gold);

        // Resting arm (left of screen) with white glove.
        figLine(screen, f, -76, 234, -108, 386, 34, coatLight);
        figCircle(screen, f, -76, 234, 17, coatLight);
        figCircle(screen, f, -108, 392, 19, gold);
        figCircle(screen, f, -108, 404, 17, glove);

        // Raised arm holding the bell handle.
        const sf::Vector2f shoulder{ 74.f, 234.f };
        const sf::Vector2f elbow{ 132.f, 306.f };
        const sf::Vector2f hand{ 156.f, 216.f };
        figLine(screen, f, shoulder.x, shoulder.y, elbow.x, elbow.y, 36, coatLight);
        figCircle(screen, f, shoulder.x, shoulder.y, 18, coatLight);
        figCircle(screen, f, elbow.x, elbow.y, 18, coatLight);
        figLine(screen, f, elbow.x, elbow.y, hand.x, hand.y + 8, 32, coatLight);
        figCircle(screen, f, hand.x, hand.y + 10, 19, gold);
        figLine(screen, f, hand.x, hand.y, hand.x, 256, 9, sf::Color(138, 90, 52));
        figCircle(screen, f, hand.x, hand.y, 17, glove);

        // Neck, ears, head.
        figRect(screen, f, -13, 192, 26, 32, 6, skinShade);
        figCircle(screen, f, -52, 156, 10, skin);
        figCircle(screen, f, 52, 156, 10, skin);
        figCircle(screen, f, 0, 150, 52, skin);
        figCircle(screen, f, -46, 168, 12, sf::Color(224, 224, 234));
        figCircle(screen, f, 46, 168, 12, sf::Color(224, 224, 234));

        // Face.
        figCircle(screen, f, -30, 168, 10, sf::Color(240, 150, 140, 80));
        figCircle(screen, f, 30, 168, 10, sf::Color(240, 150, 140, 80));
        figCircle(screen, f, 0, 162, 5, skinShade);

        const bool blink = std::fmod(t, 4.3f) < 0.14f;
        if (blink)
        {
            figLine(screen, f, -26, 152, -11, 152, 3, dark);
            figLine(screen, f, 11, 152, 26, 152, 3, dark);
        }
        else
        {
            figEllipse(screen, f, -18, 152, 5.5f, 7.f, dark);
            figEllipse(screen, f, 18, 152, 5.5f, 7.f, dark);
            figCircle(screen, f, -16.5f, 149, 2.f, sf::Color::White);
            figCircle(screen, f, 19.5f, 149, 2.f, sf::Color::White);
        }
        figLine(screen, f, -30, 138, -10, 135, 3.5f, sf::Color(214, 214, 226));
        figLine(screen, f, 30, 138, 10, 135, 3.5f, sf::Color(214, 214, 226));

        // Silver moustache and mouth.
        const sf::Color silver(228, 228, 238);
        figEllipse(screen, f, -12, 174, 15, 7, silver);
        figEllipse(screen, f, 12, 174, 15, 7, silver);
        if (talking && std::sin(t * 18.f) > 0.f)
            figEllipse(screen, f, 0, 188, 8, 6, sf::Color(130, 58, 70));
        else
        {
            for (int i = 0; i < 8; ++i)
            {
                float a1 = (30.f + i * 15.f) * kPi / 180.f;
                float a2 = (30.f + (i + 1) * 15.f) * kPi / 180.f;
                figLine(screen, f, 13 * std::cos(a1), 182 + 9 * std::sin(a1),
                    13 * std::cos(a2), 182 + 9 * std::sin(a2), 2.4f,
                    sf::Color(150, 78, 84));
            }
        }

        // Peaked conductor cap.
        figPoly(screen, f, { { -58, 100 }, { 58, 100 }, { 76, 50 }, { -76, 50 } },
            sf::Color(24, 36, 92));
        figEllipse(screen, f, 0, 50, 76, 13, sf::Color(40, 58, 128));
        figRect(screen, f, -62, 90, 124, 28, 8, sf::Color(20, 30, 78));
        figRect(screen, f, -62, 96, 124, 6, 2, gold);
        figPoly(screen, f, { { -52, 116 }, { 52, 116 }, { 44, 132 }, { -44, 132 } },
            sf::Color(12, 14, 34));
        figCircle(screen, f, 0, 105, 13, gold);
        {
            sf::Vector2f p = figPoint(f, 0, 105);
            drawStar(screen, p.x, p.y, 9.f * scale, 3.8f * scale, 5, 0.f, sf::Color(30, 44, 104));
        }

        // The bell: swings from the handle, rings with a decaying wobble.
        float swing = std::sin(t * 1.3f) * 3.f;
        if (ringT >= 0.f && ringT < 2.8f)
            swing += 32.f * std::exp(-1.5f * ringT) * std::sin(ringT * 17.f);
        const float rad = swing * kPi / 180.f;
        const float cs = std::cos(rad);
        const float sn = std::sin(rad);
        const sf::Vector2f pivot{ 156.f, 256.f };
        auto bellPoint = [&](float x, float y)
        {
            return figPoint(f, pivot.x + x * cs - y * sn, pivot.y + x * sn + y * cs);
        };

        drawPolygon(screen,
            { bellPoint(-6, 0), bellPoint(6, 0), bellPoint(15, 14), bellPoint(25, 46),
              bellPoint(35, 70), bellPoint(40, 82), bellPoint(-40, 82), bellPoint(-35, 70),
              bellPoint(-25, 46), bellPoint(-15, 14) },
            sf::Color(242, 198, 98));
        drawPolygon(screen,
            { bellPoint(1, 0), bellPoint(6, 0), bellPoint(15, 14), bellPoint(25, 46),
              bellPoint(35, 70), bellPoint(40, 82), bellPoint(1, 82) },
            sf::Color(210, 156, 58));
        drawPolygon(screen,
            { bellPoint(-12, 16), bellPoint(-7, 16), bellPoint(-18, 62), bellPoint(-24, 62) },
            sf::Color(255, 244, 200, 170));
        drawPolygon(screen,
            { bellPoint(-44, 80), bellPoint(44, 80), bellPoint(46, 91), bellPoint(-46, 91) },
            sf::Color(190, 140, 52));
        {
            sf::Vector2f c = bellPoint(0, 98);
            drawCircle(screen, c.x, c.y, 8.f * scale, sf::Color(176, 128, 46));
            sf::Vector2f top = bellPoint(0, -2);
            drawCircle(screen, top.x, top.y, 6.f * scale, pal::goldBright);
        }

        // Sound rings and a floating "ding" right after a strike.
        const sf::Vector2f bellCentre = figPoint(f, 156.f, 300.f);
        if (ringT >= 0.f && ringT < 1.4f)
        {
            for (int ring = 0; ring < 3; ++ring)
            {
                float rt = ringT - ring * 0.22f;
                if (rt < 0.f || rt > 1.0f)
                    continue;
                float radius = (36.f + rt * 120.f) * scale;
                std::uint8_t alpha = static_cast<std::uint8_t>(180.f * (1.f - rt));
                drawCircle(screen, bellCentre.x, bellCentre.y, radius,
                    sf::Color::Transparent, withAlpha(pal::goldBright, alpha),
                    std::max(1.5f, 3.f * scale));
            }
        }

        const float br = std::max(62.f * scale, 30.f);
        bellHit = { bellCentre.x - br, bellCentre.y - br, br * 2.f, br * 2.f };
        conductorHit = { cx - 112.f * scale, feetY - 600.f * scale,
            224.f * scale, 600.f * scale };
    }

    // Returns false if this page has no image, so the drawn conductor is used.
    bool drawConductorImage(sf::RenderWindow& screen, const GuideSpot& g)
    {
        loadConductorImages();
        const int i = static_cast<int>(currentScreen);
        if (!conductorLoaded[i])
            return false;

        const sf::Vector2u size = conductorTextures[i].getSize();
        const float k = (600.f * g.scale) / size.y;   // height is set by g.scale
        sf::Sprite sprite(conductorTextures[i]);
        sprite.setScale({ k, k });
        sprite.setOrigin({ size.x / 2.f, static_cast<float>(size.y) });
        sprite.setPosition({ g.cx, g.feetY });
        screen.draw(sprite);

        conductorHit = { g.cx - size.x * k / 2.f, g.feetY - size.y * k,
                         size.x * k, size.y * k };
        bellHit = conductorHit;   // clicking him rings the bell
        return true;
    }

    void drawGuide(sf::RenderWindow& screen, const sf::Font& font)
    {
        const GuideSpot g = guideSpotFor(currentScreen);
        guideVisible = g.show;
        if (!g.show)
            return;

        const float t = now();
        const std::string line = (t < speechOverrideUntil)
            ? speechOverride : defaultLine(currentScreen);
        if (line != lastSpeechLine)
        {
            lastSpeechLine = line;
            speechStart = t;
        }

        const std::size_t shownChars = static_cast<std::size_t>(
            std::max(0.f, t - speechStart) * 55.f);
        const bool talking = shownChars < line.size();

        if (!drawConductorImage(screen, g))
            drawConductor(screen, g.cx, g.feetY, g.scale, t, talking);

        // The "ding!" floats above the bell just after it is struck.
        const float ringT = t - bellRingStart;
        if (ringT >= 0.f && ringT < 1.3f)
        {
            std::uint8_t alpha = static_cast<std::uint8_t>(255.f * (1.f - ringT / 1.3f));
            unsigned int size = static_cast<unsigned int>(std::max(14.f, 30.f * g.scale));
            sf::Text ding = makeText(font, "ding!", size,
                withAlpha(pal::goldBright, alpha), true, 1.5f);
            sf::FloatRect b = ding.getLocalBounds();
            ding.setOrigin({ b.position.x + b.size.x / 2.f, size * 0.66f });
            const float dingX = std::min(
                bellHit.x + bellHit.width / 2.f + 34.f * g.scale,
                1700.f - b.size.x / 2.f - 16.f);
            ding.setPosition({ dingX, bellHit.y - 10.f * g.scale - ringT * 34.f });
            ding.setRotation(sf::degrees(-8.f));
            screen.draw(ding);
        }

        // Speech bubble.
        const unsigned int size = g.scale > 0.5f ? 17 : 15;
        const float pad = 16.f;
        const std::vector<std::string> lines =
            wrapLines(font, line, size, g.bubbleW - pad * 2.f);
        const float lineH = size * 1.42f;
        const float h = pad + lines.size() * lineH + pad * 0.7f;
        Rect b{ g.bubbleX, g.bottomAnchored ? g.bubbleY - h : g.bubbleY, g.bubbleW, h };

        const sf::Vector2f head{ g.cx, g.feetY - 600.f * g.scale + 150.f * g.scale };
        std::vector<sf::Vector2f> tail;
        if (head.y > b.y + b.height + 6.f)
        {
            float x0 = std::clamp(head.x, b.x + 34.f, b.x + b.width - 34.f);
            tail = { { x0 - 12.f, b.y + b.height - 4.f }, { x0 + 12.f, b.y + b.height - 4.f },
                { x0 + (head.x - x0) * 0.3f, b.y + b.height + 17.f } };
        }
        else if (head.x > b.x + b.width)
        {
            float y0 = std::clamp(head.y, b.y + 24.f, b.y + b.height - 24.f);
            tail = { { b.x + b.width - 4.f, y0 - 12.f }, { b.x + b.width - 4.f, y0 + 12.f },
                { b.x + b.width + 17.f, y0 } };
        }
        else
        {
            float y0 = std::clamp(head.y, b.y + 24.f, b.y + b.height - 24.f);
            tail = { { b.x + 4.f, y0 - 12.f }, { b.x + 4.f, y0 + 12.f },
                { b.x - 17.f, y0 } };
        }

        const sf::Color paper(255, 249, 234, 250);
        drawPolygon(screen, tail, paper, pal::gold, 2.f);
        drawSoftShadow(screen, b, 16.f, 3, 5.f, 22);
        drawRounded(screen, b, 16.f, paper, pal::gold, 2.f);
        // Cover the tail seam so the bubble and tail read as one shape.
        drawPolygon(screen, tail, paper);
        drawRounded(screen, { b.x + 3.f, b.y + 3.f, b.width - 6.f, b.height - 6.f },
            14.f, paper);

        std::size_t remaining = shownChars;
        for (std::size_t i = 0; i < lines.size(); ++i)
        {
            std::string part = lines[i].substr(0, std::min(remaining, lines[i].size()));
            remaining -= std::min(remaining, lines[i].size() + 1);
            drawTextMid(screen, font, part, b.x + pad,
                b.y + pad + i * lineH + lineH / 2.f, size, pal::ink);
        }
    }
    void drawHomeScreen(sf::RenderWindow& screen, const sf::Font& font)
    {
        drawSpaceBackground(screen);
        {
            static sf::Texture wide;
            static bool wideLoaded = wide.loadFromFile("assets/backgrounds/home.png");
            if (wideLoaded)
            {
                wide.setSmooth(true);
                const sf::Vector2u size = wide.getSize();
                sf::Sprite hero(wide);
                hero.setScale({ 1700.f / size.x, 880.f / size.y });
                screen.draw(hero);
            }
        }

        drawGlassPanel(screen, { 1095.f, 125.f, 510.f, 650.f });

        drawTitle(screen, font, "WELCOME,", { 1095, 200, 510, 44 }, 34, pal::cream);
        drawTitle(screen, font, "TRAVELLER!", { 1095, 244, 510, 44 }, 34, pal::cream);
        drawDivider(screen, 1350.f, 298.f, 140.f);
        drawCenteredText(screen, font, "Choose an option:",
            { 1095, 306, 510, 24 }, 16, pal::mist);


        drawButton(screen, font, "Passenger Login", { 1160, 335, 380, 65 },
            ButtonStyle::Primary);
        drawButton(screen, font, "Passenger Registration", { 1160, 420, 380, 65 },
            ButtonStyle::Accent);
        drawButton(screen, font, "Admin Login", { 1160, 505, 380, 65 },
            ButtonStyle::Success);
        drawButton(screen, font, "Exit", { 1160, 590, 380, 65 },
            ButtonStyle::Danger);

        drawCenteredText(screen, font, "A magical journey starts with one click.",
            { 1095, 692, 510, 30 }, 15, pal::mist);
    }
    void drawLoginScreen(sf::RenderWindow& screen, const sf::Font& font)
    {
        drawSpaceBackground(screen);
        drawGlassPanel(screen, { 845.f, 105.f, 760.f, 700.f });

        drawTitle(screen, font, "Passenger Login", { 965, 190, 520, 55 }, 38);
        drawCenteredText(screen, font, "Enter your credentials",
            { 1000, 245, 450, 30 }, 18, pal::mist);
        drawDivider(screen, 1225.f, 288.f, 170.f);

        drawInput(screen, font, "Username", loginUsername,
            { 965, 335, 520, 64 }, activeField == InputField::LoginUsername,
            false, "Username");
        drawInput(screen, font, "Password", loginPassword,
            { 965, 455, 520, 64 }, activeField == InputField::LoginPassword,
            true, "Password");

        if (!statusMessage.empty())
            drawTextMid(screen, font, statusMessage, 969.f, 546.f, 16,
                statusMessage.rfind("Registration", 0) == 0 ? pal::teal : pal::alert);

        drawButton(screen, font, "Login", { 1035, 585, 380, 70 },
            ButtonStyle::Primary, Glyph::Next, false, 21);
        drawButton(screen, font, "Back", { 1110, 690, 230, 56 },
            ButtonStyle::Secondary, Glyph::Back);
    }

    void drawRegistrationScreen(sf::RenderWindow& screen, const sf::Font& font)
    {
        drawSpaceBackground(screen);
        drawGlassPanel(screen, { 790.f, 120.f, 820.f, 600.f });

        drawTitle(screen, font, "Passenger Registration", { 930, 170, 540, 52 }, 32);
        drawCenteredText(screen, font, "Join the Galaxy Express",
            { 990, 218, 420, 26 }, 16, pal::mist);

        drawInput(screen, font, "Full Name", registerName,
            { 940, 285, 520, 52 }, activeField == InputField::RegisterName,
            false, "Enter full name");
        drawInput(screen, font, "Username", registerUsername,
            { 940, 380, 520, 52 }, activeField == InputField::RegisterUsername,
            false, "Choose a username");
        drawInput(screen, font, "Password", registerPassword,
            { 940, 475, 520, 52 }, activeField == InputField::RegisterPassword,
            true, "Create a password");

        if (!statusMessage.empty())
            drawTextMid(screen, font, statusMessage, 944.f, 565.f, 15, pal::alert);

        drawButton(screen, font, "Register", { 1060, 615, 250, 55 },
            ButtonStyle::Primary, Glyph::Next);
        drawButton(screen, font, "Back", { 1330, 615, 180, 55 },
            ButtonStyle::Secondary, Glyph::Back);
    }
    std::string formatMoney(float value)
    {
        std::ostringstream out;
        out << std::fixed << std::setprecision(2) << value;
        return out.str();
    }

    std::string formatNumber(float value)
    {
        std::ostringstream out;
        out << value;
        return out.str();
    }

    std::string passengerNameById(int id)
    {
        for (int i = 0; i < userCount; ++i)
            if (passengers[i].passengerId == id)
                return passengers[i].name;
        return "Passenger " + std::to_string(id);
    }

    std::string routeNameById(int routeId)
    {
        int index = findRouteIndex(routeId);
        return index < 0 ? "Unknown route" : routes[index].to;
    }

    std::string bookingSeats(const Booking& b)
    {
        std::string text;
        for (int i = 0; i < b.numberOfSeats; ++i)
        {
            if (i > 0)
                text += ", ";
            text += b.seatLabels[i];
        }
        return text;
    }

    // Fills result[] with the booking indexes of the logged-in passenger.
    int collectMyBookings(int result[], int maxCount)
    {
        int found = 0;
        for (int i = 0; i < bookingCount && found < maxCount; ++i)
            if (bookings[i].passengerId == currentUserId)
                result[found++] = i;
        return found;
    }

    const RouteTheme& themeForRoute(int routeId)
    {
        int index = (routeId - 1) % 5;
        if (index < 0)
            index = 0;
        return routeThemes[index];
    }

    int safeRouteIndex()
    {
        if (routeCount == 0)
            return -1;
        if (selectedRoute < 0 || selectedRoute >= routeCount)
            selectedRoute = 0;
        return selectedRoute;
    }

    void clearSeatSelection()
    {
        for (int row = 0; row < 10; ++row)
            for (int col = 0; col < 4; ++col)
                selectedSeats[row][col] = false;
        selectedSeatCount = 0;
    }

    void updateSeatCount()
    {
        selectedSeatCount = 0;
        for (int row = 0; row < 10; ++row)
            for (int col = 0; col < 4; ++col)
                if (selectedSeats[row][col])
                    ++selectedSeatCount;
    }

    // Same label style as the booking module: row number then column letter.
    std::string seatLabel(int row, int col)
    {
        return std::to_string(row + 1) + std::string(1, static_cast<char>('A' + col));
    }

    std::string selectedSeatLabels()
    {
        std::string text;
        for (int row = 0; row < 10; ++row)
            for (int col = 0; col < 4; ++col)
                if (selectedSeats[row][col])
                {
                    if (!text.empty())
                        text += ", ";
                    text += seatLabel(row, col);
                }
        return text;
    }

    Rect seatRect(int row, int col)
    {
        return { 590.f + col * 130.f, 270.f + row * 43.f, 76.f, 31.f };
    }

    // Rows 1 and 2 are reserved for women and children.
    bool seatReserved(int row)
    {
        return row < 2 && !isWomanOrChild;
    }

    Rect routeCardRect(int index, int total)
    {
        float width = total * 280.f + (total - 1) * 40.f;
        float start = (1700.f - width) / 2.f;
        return { start + index * 320.f, 220.f, 280.f, 440.f };
    }

    struct PlanetStyle
    {
        sf::Color base;
        bool ring;
        sf::Color ringColor;
    };

    const PlanetStyle planetStyles[5] =
    {
        { sf::Color(214, 150, 86), false, sf::Color() },
        { sf::Color(170, 140, 226), true, sf::Color(255, 226, 160) },
        { sf::Color(86, 150, 196), false, sf::Color() },
        { sf::Color(98, 168, 100), false, sf::Color() },
        { sf::Color(150, 170, 230), true, sf::Color(222, 232, 255) }
    };

    void drawPlanetRing(sf::RenderWindow& screen, float cx, float cy, float r,
        sf::Color color, bool front)
    {
        const float tilt = -18.f * kPi / 180.f;
        const float rx = r * 1.75f;
        const float ry = r * 0.46f;
        const int steps = 28;
        const float from = front ? 0.f : kPi;

        sf::Vector2f previous;
        for (int i = 0; i <= steps; ++i)
        {
            float a = from + kPi * i / steps;
            float ex = rx * std::cos(a);
            float ey = ry * std::sin(a);
            sf::Vector2f p{ cx + ex * std::cos(tilt) - ey * std::sin(tilt),
                cy + ex * std::sin(tilt) + ey * std::cos(tilt) };
            if (i > 0)
                drawThickLine(screen, previous, p, r * 0.12f, color);
            previous = p;
        }
    }

    void drawPlanet(sf::RenderWindow& screen, float cx, float cy, float r,
        int index)
    {
        const PlanetStyle& style = planetStyles[index];

        if (style.ring)
            drawPlanetRing(screen, cx, cy, r, withAlpha(style.ringColor, 190), false);

        // Dark body, then lighter discs shifted toward the light for volume.
        drawCircle(screen, cx, cy, r, mix(style.base, sf::Color(10, 14, 50), 0.55f));
        for (int k = 0; k < 6; ++k)
        {
            float shrink = 1.f - 0.12f * k;
            float shift = r * 0.07f * k;
            drawCircle(screen, cx - shift, cy - shift, r * shrink * 0.97f,
                mix(style.base, sf::Color::White, 0.07f * k));
        }

        const float spots[3][3] = { { -0.30f, 0.10f, 0.20f }, { 0.20f, -0.25f, 0.14f },
            { 0.05f, 0.38f, 0.16f } };
        for (int k = 0; k < 3; ++k)
        {
            float sx = spots[k][0] * (index % 2 ? -1.f : 1.f);
            drawCircle(screen, cx + sx * r, cy + spots[k][1] * r, spots[k][2] * r,
                withAlpha(mix(style.base, sf::Color(10, 14, 50), 0.4f), 90));
        }

        if (style.ring)
            drawPlanetRing(screen, cx, cy, r, withAlpha(style.ringColor, 230), true);
    }

    void drawRouteCard(
        sf::RenderWindow& screen,
        const sf::Font& font,
        int index,
        Rect area
    )
    {
        const Route& route = routes[index];
        const RouteTheme& theme = themeForRoute(route.routeId);
        const bool selected = index == selectedRoute;
        const bool hover = hovered(area);
        Rect shown = area;
        if (selected || hover)
            shown.y -= 7.f;

        drawGlassPanel(screen, shown, 24.f,
            selected ? sf::Color(22, 32, 84, 238) : pal::glass,
            selected ? pal::goldBright : sf::Color(150, 162, 220));

        const float cx = shown.x + shown.width / 2.f;
        drawPlanet(screen, cx, shown.y + 95.f, 44.f, (route.routeId - 1) % 5);

        drawCenteredText(screen, font, route.to,
            { shown.x + 10.f, shown.y + 168.f, shown.width - 20.f, 30.f }, 21,
            pal::cream, true);
        drawCenteredText(screen, font, theme.theme,
            { shown.x + 10.f, shown.y + 200.f, shown.width - 20.f, 20.f }, 12,
            pal::gold, true, 2.6f);
        drawDivider(screen, cx, shown.y + 234.f, 58.f);

        std::vector<std::string> lines = wrapLines(font, theme.description,
            15, shown.width - 56.f);
        for (std::size_t i = 0; i < lines.size() && i < 2; ++i)
            drawCenteredText(screen, font, lines[i],
                { shown.x + 20.f, shown.y + 250.f + i * 23.f, shown.width - 40.f, 22.f },
                15, pal::mist);

        drawCenteredText(screen, font,
            "Departs " + route.departureTime + "  |  Bus " + route.busNumber,
            { shown.x + 10.f, shown.y + 310.f, shown.width - 20.f, 22.f }, 14, pal::cream);
        drawCenteredText(screen, font,
            formatMoney(route.fare) + " per seat  |  " +
            std::to_string(countFreeSeats(route.routeId)) + " free",
            { shown.x + 10.f, shown.y + 334.f, shown.width - 20.f, 22.f }, 14, pal::mist);

        drawButton(screen, font, selected ? "Selected" : "Select",
            { shown.x + 45.f, shown.y + shown.height - 62.f, shown.width - 90.f, 44.f },
            selected ? ButtonStyle::Primary : ButtonStyle::Secondary,
            Glyph::None, false, 18);
    }

    void drawRouteSelectionScreen(sf::RenderWindow& screen, const sf::Font& font)
    {
        drawSpaceBackground(screen);
        drawTitle(screen, font, "Select Your Route", { 400, 62, 900, 56 }, 40,
            pal::cream);
        drawCenteredText(screen, font,
            currentUserName.empty() ? "Where shall we go?"
            : "Where shall we go, " + currentUserName + "?",
            { 400, 118, 900, 28 }, 18, sf::Color(214, 208, 238));
        drawDivider(screen, 850.f, 160.f, 180.f);

        if (routeCount == 0)
        {
            drawGlassPanel(screen, { 350, 300, 1000, 160 });
            drawCenteredText(screen, font,
                "No routes were loaded. Make sure routes.txt is next to the program.",
                { 350, 300, 1000, 160 }, 20, pal::alert);
        }
        else
        {
            for (int i = 0; i < routeCount; ++i)
                drawRouteCard(screen, font, i, routeCardRect(i, routeCount));
        }

        drawButton(screen, font, "Back", { 100, 775, 190, 58 },
            ButtonStyle::Secondary, Glyph::Back);
        drawButton(screen, font, "My Bookings", { 700, 775, 300, 58 },
            ButtonStyle::Accent);
        drawButton(screen, font, "Next", { 1400, 775, 200, 58 },
            ButtonStyle::Primary, Glyph::Next);
    }

    const Rect chipStudent{ 1270, 526, 140, 40 };
    const Rect chipGeneral{ 1426, 526, 140, 40 };
    const Rect chipWoman{ 1270, 604, 140, 40 };
    const Rect chipOther{ 1426, 604, 140, 40 };

    void drawLegendItem(sf::RenderWindow& screen, const sf::Font& font,
        const std::string& label, float y, sf::Color color)
    {
        drawRounded(screen, { 140.f, y - 11.f, 34.f, 22.f }, 7.f, color,
            sf::Color(229, 241, 255, 200), 1.5f);
        drawTextMid(screen, font, label, 192.f, y, 18, pal::cream);
    }

    void drawSeatSelectionScreen(sf::RenderWindow& screen, const sf::Font& font)
    {
        drawSpaceBackground(screen);
        const int routeIndex = safeRouteIndex();
        const int routeId = routeIndex < 0 ? 1 : routes[routeIndex].routeId;

        drawTitle(screen, font, "Select Your Seats", { 450, 52, 800, 56 }, 40,
            pal::cream);
        drawCenteredText(screen, font,
            routeIndex < 0 ? "Choose up to four seats"
            : "Choose up to four seats to " + routes[routeIndex].to,
            { 400, 106, 900, 26 }, 17, sf::Color(214, 208, 238));
        drawDivider(screen, 850.f, 146.f, 180.f);

        // Legend
        drawGlassPanel(screen, { 105, 210, 285, 390 });
        drawCaption(screen, font, "SEAT LEGEND", 140.f, 250.f);
        drawLegendItem(screen, font, "Available", 318.f, sf::Color(66, 184, 150));
        drawLegendItem(screen, font, "Booked", 380.f, sf::Color(138, 76, 104));
        drawLegendItem(screen, font, "Selected", 442.f, sf::Color(246, 194, 78));
        drawLegendItem(screen, font, "Rows 1-2: reserved", 504.f,
            sf::Color(84, 96, 170));

        // Seat map
        drawGlassPanel(screen, { 435, 190, 770, 545 });
        const char columns[4] = { 'A', 'B', 'C', 'D' };
        for (int col = 0; col < 4; ++col)
            drawCenteredText(screen, font, std::string(1, columns[col]),
                { seatRect(0, col).x, 224, 76, 28 }, 17, pal::gold, true);

        for (int i = 0; i < 12; ++i)
            drawRounded(screen, { 821.f, 262.f + i * 36.f, 3.f, 18.f }, 1.5f,
                sf::Color(255, 255, 255, 36));

        for (int row = 0; row < 10; ++row)
        {
            drawCenteredText(screen, font, std::to_string(row + 1),
                { 520.f, seatRect(row, 0).y, 36.f, 31.f }, 14, pal::mist);

            for (int col = 0; col < 4; ++col)
            {
                Rect seat = seatRect(row, col);
                const bool booked = !isSeatFree(routeId, row, col);
                const bool picked = selectedSeats[row][col];
                const bool reserved = !booked && seatReserved(row);
                const bool hover = !booked && !reserved && hovered(seat);

                sf::Color base(66, 184, 150);
                sf::Color edge(190, 244, 226);
                sf::Color label(8, 38, 40);
                if (booked)
                {
                    base = sf::Color(138, 76, 104);
                    edge = sf::Color(190, 128, 152);
                    label = sf::Color(226, 190, 206);
                }
                else if (picked)
                {
                    base = sf::Color(246, 194, 78);
                    edge = sf::Color(255, 236, 170);
                    label = pal::ink;
                }
                else if (reserved)
                {
                    base = sf::Color(84, 96, 170);
                    edge = sf::Color(170, 180, 230);
                    label = pal::cream;
                }
                else if (hover)
                    base = sf::Color(96, 214, 178);

                drawRounded(screen, { seat.x, seat.y + 2.f, seat.width, seat.height },
                    9.f, sf::Color(3, 6, 28, 110));
                drawRounded(screen, seat, 9.f, base, edge, 1.5f);
                drawCenteredText(screen, font, seatLabel(row, col), seat, 12, label, true);
            }
        }

        // Summary
        drawGlassPanel(screen, { 1240, 190, 350, 545 });
        drawCaption(screen, font, "YOUR SELECTION", 1270.f, 228.f);

        drawTextMid(screen, font, "Destination", 1270.f, 264.f, 14, pal::mist);
        drawTextMid(screen, font, routeIndex < 0 ? "-" : routes[routeIndex].to,
            1270.f, 288.f, 19, pal::cream, true);

        drawTextMid(screen, font, "Seats", 1270.f, 324.f, 14, pal::mist);
        drawTextMid(screen, font,
            selectedSeatCount == 0 ? "None chosen yet" : selectedSeatLabels(),
            1270.f, 348.f, 18,
            selectedSeatCount == 0 ? pal::mist : pal::goldBright, true);

        drawTextMid(screen, font, "Seat count", 1270.f, 386.f, 14, pal::mist);
        drawTextMid(screen, font, std::to_string(selectedSeatCount) + " / 4",
            1270.f, 412.f, 24, pal::goldBright, true);

        drawTextMid(screen, font, "Fare", 1270.f, 452.f, 14, pal::mist);
        std::string fareText = "-";
        if (routeIndex >= 0 && selectedSeatCount > 0)
        {
            float fare = calculateFare(routes[routeIndex].fare, selectedSeatCount, isStudent);
            if (fare >= 0.f)
                fareText = formatMoney(fare) + " credits";
        }
        drawTextMid(screen, font, fareText, 1270.f, 476.f, 19, pal::cream, true);

        drawTextMid(screen, font, "Passenger type (20% student discount)", 1270.f,
            512.f, 14, pal::mist);
        drawButton(screen, font, "Student", chipStudent,
            isStudent ? ButtonStyle::Primary : ButtonStyle::Secondary,
            Glyph::None, false, 15);
        drawButton(screen, font, "General", chipGeneral,
            !isStudent ? ButtonStyle::Primary : ButtonStyle::Secondary,
            Glyph::None, false, 15);

        drawTextMid(screen, font, "Traveller (rows 1-2 rule)", 1270.f, 590.f, 14, pal::mist);
        drawButton(screen, font, "Woman / child", chipWoman,
            isWomanOrChild ? ButtonStyle::Primary : ButtonStyle::Secondary,
            Glyph::None, false, 15);
        drawButton(screen, font, "Other", chipOther,
            !isWomanOrChild ? ButtonStyle::Primary : ButtonStyle::Secondary,
            Glyph::None, false, 15);

        if (!statusMessage.empty())
        {
            std::vector<std::string> lines = wrapLines(font, statusMessage, 14, 290.f);
            for (std::size_t i = 0; i < lines.size() && i < 3; ++i)
                drawTextMid(screen, font, lines[i], 1270.f, 672.f + i * 20.f, 14,
                    pal::alert);
        }

        drawButton(screen, font, "Back", { 105, 775, 190, 58 },
            ButtonStyle::Secondary, Glyph::Back);
        drawButton(screen, font, "Confirm", { 1400, 775, 200, 58 },
            ButtonStyle::Primary, Glyph::Next);
    }
    void drawBarcode(sf::RenderWindow& screen, float x, float y, float width,
        float height, const std::string& seedText)
    {
        unsigned int seed = 7u;
        for (char c : seedText)
            seed = seed * 31u + static_cast<unsigned char>(c);
        std::mt19937 rng(seed);

        float cursor = x;
        while (cursor < x + width - 6.f)
        {
            float barWidth = static_cast<float>(1 + rng() % 4);
            if (rng() % 2 == 0)
                drawRounded(screen, { cursor, y, barWidth, height }, 0.5f,
                    sf::Color(247, 240, 228, 215));
            cursor += barWidth + static_cast<float>(1 + rng() % 3);
        }
    }

    void drawTicketRow(sf::RenderWindow& screen, const sf::Font& font,
        const std::string& label, const std::string& value, float midY,
        unsigned int valueSize = 19)
    {
        drawCaption(screen, font, label, 920.f, midY, pal::gold);
        drawTextMid(screen, font, value, 1075.f, midY, valueSize, pal::cream, true);
        drawRounded(screen, { 920.f, midY + 22.f, 470.f, 1.f }, 0.5f,
            sf::Color(255, 255, 255, 26));
    }

    void drawTicketScreen(sf::RenderWindow& screen, const sf::Font& font)
    {
        drawSpaceBackground(screen);
        drawGlassPanel(screen, { 270, 145, 1160, 570 });

        if (viewedBooking < 0 || viewedBooking >= bookingCount)
        {
            drawCenteredText(screen, font, "No ticket to show.",
                { 270, 145, 1160, 570 }, 24, pal::mist);
        }
        else
        {
            const Booking& b = bookings[viewedBooking];
            const int routeIndex = findRouteIndex(b.routeId);
            const bool cancelled = b.status == "Cancelled";

            drawTitle(screen, font, cancelled ? "Booking Cancelled" : "Booking Confirmed",
                { 420, 172, 860, 52 }, 38, cancelled ? pal::rose : pal::goldBright);
            drawCenteredText(screen, font,
                routeIndex < 0 ? "Your journey"
                : routes[routeIndex].from + " to " + routes[routeIndex].to,
                { 470, 224, 760, 28 }, 18, pal::mist);
            drawDivider(screen, 850.f, 268.f, 300.f);

            for (int i = 0; i < 17; ++i)
                drawRounded(screen, { 849.f, 300.f + i * 21.f, 3.f, 11.f }, 1.5f,
                    withAlpha(pal::gold, 150));

            drawCaption(screen, font, "GALAXY EXPRESS", 360.f, 318.f, pal::goldBright);
            drawBus(screen, 358.f, 345.f, 0.72f);
            drawTextMid(screen, font, "TICKET NO.", 360.f, 676.f, 12, pal::gold, true, 2.4f);
            drawTextMid(screen, font, std::to_string(b.ticketNo), 462.f, 676.f, 18,
                pal::cream, true, 1.5f);

            drawTicketRow(screen, font, "PASSENGER", passengerNameById(b.passengerId), 325.f);
            drawTicketRow(screen, font, "ROUTE", routeNameById(b.routeId), 380.f);
            drawTicketRow(screen, font, "DEPARTURE",
                routeIndex < 0 ? "-" : routes[routeIndex].departureTime + "   |   Bus " +
                routes[routeIndex].busNumber, 435.f, 17);
            drawTicketRow(screen, font, "SEATS", bookingSeats(b), 490.f);
            drawTicketRow(screen, font, "FARE", formatMoney(b.totalFare) + " credits", 545.f, 18);

            drawBarcode(screen, 920.f, 600.f, 470.f, 52.f,
                std::to_string(b.ticketNo) + bookingSeats(b));

            if (!ticketActionMessage.empty())
                drawTextMid(screen, font, ticketActionMessage, 920.f, 678.f, 15, pal::teal);
        }

        drawButton(screen, font, "Print Ticket", { 335, 755, 240, 60 },
            ButtonStyle::Primary);
        drawButton(screen, font, "My Bookings", { 595, 755, 240, 60 },
            ButtonStyle::Accent);
        drawButton(screen, font, "Book Another Journey", { 855, 755, 300, 60 },
            ButtonStyle::Accent);
        drawButton(screen, font, "Home", { 1175, 755, 190, 60 },
            ButtonStyle::Secondary);
    }

    const int maxVisibleBookings = 5;

    Rect bookingRowRect(int visibleIndex)
    {
        return { 160.f, 308.f + visibleIndex * 66.f, 1380.f, 56.f };
    }

    Rect bookingViewRect(int visibleIndex)
    {
        Rect row = bookingRowRect(visibleIndex);
        return { 1210.f, row.y + 7.f, 100.f, 42.f };
    }

    Rect bookingCancelRect(int visibleIndex)
    {
        Rect row = bookingRowRect(visibleIndex);
        return { 1324.f, row.y + 7.f, 120.f, 42.f };
    }

    void drawMyBookingsScreen(sf::RenderWindow& screen, const sf::Font& font)
    {
        drawSpaceBackground(screen);
        drawText(screen, font, "My Bookings", 130.f, 60.f, 40, pal::goldBright, true, 1.5f);
        drawText(screen, font, "Your travel history", 133.f, 114.f, 18, pal::mist);

        drawGlassPanel(screen, { 130, 220, 1440, 430 });

        const float colX[6] = { 190, 320, 580, 770, 980, 1210 };
        const std::string headings[6] =
        { "TICKET", "ROUTE", "DEPARTURE", "SEATS", "STATUS", "ACTION" };
        for (int i = 0; i < 6; ++i)
            drawCaption(screen, font, headings[i], colX[i], 262.f);
        drawGradientH(screen, { 175.f, 288.f, 1350.f, 1.5f },
            withAlpha(pal::gold, 20), withAlpha(pal::gold, 160));

        int mine[INITIAL_BOOKING_CAPACITY];
        const int mineCount = collectMyBookings(mine, INITIAL_BOOKING_CAPACITY);

        if (mineCount == 0)
        {
            drawCenteredText(screen, font,
                "No bookings yet. Choose a route to begin your journey.",
                { 250, 380, 1200, 80 }, 22, pal::mist);
        }
        else
        {
            const int maxScroll = std::max(0, mineCount - maxVisibleBookings);
            bookingScrollOffset = std::clamp(bookingScrollOffset, 0, maxScroll);
            const int first = maxScroll - bookingScrollOffset;
            for (int v = 0; v < std::min(mineCount, maxVisibleBookings); ++v)
            {
                const Booking& b = bookings[mine[first + v]];
                const int routeIndex = findRouteIndex(b.routeId);
                Rect row = bookingRowRect(v);
                float mid = row.y + row.height / 2.f;
                const bool active = b.status == "Active";

                if (v % 2 == 0)
                    drawRounded(screen, row, 14.f, sf::Color(255, 255, 255, 14));
                drawTextMid(screen, font, std::to_string(b.ticketNo), colX[0], mid, 17,
                    pal::goldBright, true);
                drawTextMid(screen, font, routeNameById(b.routeId), colX[1], mid, 16);
                drawTextMid(screen, font, routeIndex < 0 ? "-" : routes[routeIndex].departureTime,
                    colX[2], mid, 16, pal::mist);
                drawTextMid(screen, font, bookingSeats(b), colX[3], mid, 16);

                sf::Color tone = active ? pal::teal : pal::rose;
                float pillW = textWidth(font, b.status, 14, true) + 28.f;
                drawRounded(screen, { colX[4] - 8.f, mid - 14.f, pillW, 28.f }, 14.f,
                    withAlpha(tone, 50), withAlpha(tone, 170), 1.f);
                drawTextMid(screen, font, b.status, colX[4] + 6.f, mid, 14, tone, true);

                drawButton(screen, font, "View", bookingViewRect(v),
                    ButtonStyle::Accent, Glyph::None, false, 16);
                if (active)
                    drawButton(screen, font,
                        pendingCancelTicket == b.ticketNo ? "Sure?" : "Cancel",
                        bookingCancelRect(v), ButtonStyle::Danger, Glyph::None, false, 16);
            }
        }
        if (!statusMessage.empty())
        {
            drawRounded(screen,
                { 430.f, 654.f, 850.f, 42.f },
                12.f,
                sf::Color(25, 20, 65, 240),
                pal::gold,
                1.5f);

            sf::Text refundText = makeText(
                font, statusMessage, 17, pal::goldBright, true);

            sf::FloatRect bounds = refundText.getLocalBounds();

            refundText.setOrigin({
                bounds.position.x + bounds.size.x / 2.f,
                bounds.position.y + bounds.size.y / 2.f
                });

            refundText.setPosition({ 855.f, 675.f });
            screen.draw(refundText);
        }

        drawButton(screen, font, "Back to Home", { 130, 710, 230, 60 },
            ButtonStyle::Secondary, Glyph::Back);
        drawButton(screen, font, "Book Another Journey", { 1240, 710, 330, 60 },
            ButtonStyle::Primary, Glyph::Next);
    }
    void drawAdminLoginScreen(sf::RenderWindow& screen, const sf::Font& font)
    {
        drawSpaceBackground(screen);
        drawGlassPanel(screen, { 845, 125, 760, 650 });

        drawTitle(screen, font, "Administrator Login", { 960, 200, 530, 52 }, 36);
        drawCenteredText(screen, font, "Access the control panel",
            { 1000, 252, 450, 28 }, 18, pal::mist);
        drawDivider(screen, 1225.f, 296.f, 170.f);

        drawInput(screen, font, "Admin Username", adminUsername,
            { 970, 345, 510, 62 }, activeField == InputField::AdminUsername,
            false, "Admin username");
        drawInput(screen, font, "Password", adminPassword,
            { 970, 460, 510, 62 }, activeField == InputField::AdminPassword,
            true, "Password");

        if (!statusMessage.empty())
            drawTextMid(screen, font, statusMessage, 974.f, 548.f, 15, pal::alert);

        drawButton(screen, font, "Login", { 1040, 585, 370, 65 },
            ButtonStyle::Primary, Glyph::Next, false, 21);
        drawButton(screen, font, "Back", { 1120, 680, 220, 55 },
            ButtonStyle::Secondary, Glyph::Back);
    }

    void drawAdminTableHeader(sf::RenderWindow& screen, const sf::Font& font,
        const std::string headings[], const float xs[], int count)
    {
        for (int i = 0; i < count; ++i)
            drawCaption(screen, font, headings[i], xs[i], 268.f);
        drawGradientH(screen, { 490.f, 292.f, 1080.f, 1.5f },
            withAlpha(pal::gold, 30), withAlpha(pal::gold, 170));
    }

    Rect routeEditRect(int index)
    {
        return { 1466.f, 312.f + index * 72.f + 8.f, 100.f, 40.f };
    }

    const Rect formDestination{ 520, 270, 460, 56 };
    const Rect formTime{ 1040, 270, 460, 56 };
    const Rect formBus{ 520, 390, 460, 56 };
    const Rect formDistance{ 1040, 390, 460, 56 };
    const Rect formRate{ 520, 510, 460, 56 };
    const Rect formSave{ 520, 640, 220, 58 };
    const Rect formCancel{ 770, 640, 220, 58 };

    void drawRouteForm(sf::RenderWindow& screen, const sf::Font& font)
    {
        drawText(screen, font,
            routeFormIndex < 0 ? "Add Route" : "Edit Route", 490.f, 166.f, 30,
            pal::goldBright, true);

        drawInput(screen, font, "Destination", editDestination, formDestination,
            activeField == InputField::EditDestination, false, "e.g. Celestia Moon");
        drawInput(screen, font, "Departure time (HH:MM)", editTime, formTime,
            activeField == InputField::EditTime, false, "e.g. 08:00");
        drawInput(screen, font, "Bus number", editBus, formBus,
            activeField == InputField::EditBus, false, "e.g. GX-101");
        drawInput(screen, font, "Distance (light-years)", editDistance, formDistance,
            activeField == InputField::EditDistance, false, "e.g. 120");
        drawInput(screen, font, "Rate (credits per light-year)", editRate, formRate,
            activeField == InputField::EditRate, false, "e.g. 10");

        float fare = 0.f;
        if (!editDistance.empty() && !editRate.empty())
            fare = static_cast<float>(std::atof(editDistance.c_str()) *
                std::atof(editRate.c_str()));
        drawTextMid(screen, font, "Fare per seat", 1044.f, 494.f, 15, pal::mist);
        drawTextMid(screen, font, formatMoney(fare) + " credits", 1044.f, 538.f, 22,
            pal::goldBright, true);

        drawButton(screen, font, "Save", formSave, ButtonStyle::Primary);
        drawButton(screen, font, "Cancel", formCancel, ButtonStyle::Secondary);
    }

    void drawAdminDashboard(sf::RenderWindow& screen, const sf::Font& font)
    {
        drawSpaceBackground(screen);
        drawText(screen, font, "ADMIN DASHBOARD", 105.f, 42.f, 34, pal::goldBright, true, 2.f);

        drawGlassPanel(screen, { 75, 135, 330, 660 }, 24.f,
            sf::Color(12, 18, 54, 235));
        drawCaption(screen, font, "NAVIGATION", 108.f, 166.f);

        drawButton(screen, font, "Manage Routes", { 105, 190, 270, 60 },
            ButtonStyle::Nav, Glyph::None,
            adminSection == AdminSection::ManageRoutes ||
            adminSection == AdminSection::RouteOverview);
        drawButton(screen, font, "View Bookings", { 105, 280, 270, 60 },
            ButtonStyle::Nav, Glyph::None, adminSection == AdminSection::ViewBookings);
        drawButton(screen, font, "Generate Report", { 105, 370, 270, 60 },
            ButtonStyle::Nav, Glyph::None, adminSection == AdminSection::Reports);
        drawButton(screen, font, "Settings", { 105, 460, 270, 60 },
            ButtonStyle::Nav, Glyph::None, adminSection == AdminSection::Settings);
        drawButton(screen, font, "Logout", { 105, 675, 270, 60 },
            ButtonStyle::Danger);

        drawGlassPanel(screen, { 445, 135, 1180, 660 });

        const bool routesTab = adminSection == AdminSection::RouteOverview ||
            adminSection == AdminSection::ManageRoutes;

        if (routesTab && routeFormOpen)
        {
            drawRouteForm(screen, font);
        }
        else if (routesTab)
        {
            drawText(screen, font, "Route Overview", 490.f, 166.f, 30, pal::goldBright, true);
            drawButton(screen, font, "+ Add Route", { 1400, 165, 180, 52 },
                ButtonStyle::Accent, Glyph::None, false, 17);

            const std::string headings[6] =
            { "DESTINATION", "DEPARTS", "BUS", "FARE / SEAT", "FREE SEATS", "ACTION" };
            const float xs[6] = { 500, 790, 920, 1040, 1230, 1466 };
            drawAdminTableHeader(screen, font, headings, xs, 6);

            for (int i = 0; i < routeCount; ++i)
            {
                float y = 312.f + i * 72.f;
                float mid = y + 28.f;
                if (i % 2 == 0)
                    drawRounded(screen, { 480.f, y, 1100.f, 56.f }, 14.f,
                        sf::Color(255, 255, 255, 14));
                drawTextMid(screen, font, routes[i].to, 500.f, mid, 19, pal::cream, true);
                drawTextMid(screen, font, routes[i].departureTime, 790.f, mid, 17);
                drawTextMid(screen, font, routes[i].busNumber, 920.f, mid, 17, pal::mist);
                drawTextMid(screen, font, formatMoney(routes[i].fare), 1040.f, mid, 17,
                    pal::goldBright);
                drawTextMid(screen, font,
                    std::to_string(countFreeSeats(routes[i].routeId)) + " / " +
                    std::to_string(ROWS * COLS), 1230.f, mid, 17, pal::teal);
                drawButton(screen, font, "Edit", routeEditRect(i),
                    ButtonStyle::Accent, Glyph::None, false, 16);
            }
            if (routeCount == 0)
                drawCenteredText(screen, font, "No routes loaded. Check routes.txt.",
                    { 480, 360, 1100, 60 }, 19, pal::alert);
        }
        else if (adminSection == AdminSection::ViewBookings)
        {
            drawText(screen, font, "Booking Overview", 490.f, 166.f, 30, pal::goldBright, true);
            drawInput(screen, font, "", bookingSearch,{ 1050.f, 155.f, 500.f, 55.f },
                activeField == InputField::BookingSearch,
                false, "Type passenger name...");
            const std::string headings[6] =
            { "TICKET", "PASSENGER", "ROUTE", "SEATS", "FARE", "STATUS" };
            const float xs[6] = { 510, 640, 900, 1120, 1290, 1440 };
            drawAdminTableHeader(screen, font, headings, xs, 6);

            const int maxRows = 10;

            int matchingBookings[INITIAL_BOOKING_CAPACITY];
            int matchingCount = 0;

            std::string searchText = bookingSearch;

            std::transform(searchText.begin(), searchText.end(),
                searchText.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

            for (int i = 0; i < bookingCount; i++)
            {
                std::string passengerName = passengerNameById(bookings[i].passengerId);

                std::transform(passengerName.begin(), passengerName.end(),
                    passengerName.begin(),
                    [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

                if (passengerName.find(searchText) != std::string::npos)
                    matchingBookings[matchingCount++] = i;
            }

            const int first = std::max(0, matchingCount - maxRows);

            for (int v = 0; v < std::min(matchingCount, maxRows); ++v)
            {
                const Booking& b = bookings[matchingBookings[first + v]];

                float y = 308.f + v * 42.f;
                float mid = y + 18.f;

                if (v % 2 == 0)
                    drawRounded(screen, { 480.f, y, 1100.f, 36.f }, 12.f,
                        sf::Color(255, 255, 255, 14));

                drawTextMid(screen, font, std::to_string(b.ticketNo), 510.f, mid, 16,
                    pal::goldBright, true);
                drawTextMid(screen, font, passengerNameById(b.passengerId), 640.f, mid, 16);
                drawTextMid(screen, font, routeNameById(b.routeId), 900.f, mid, 16);
                drawTextMid(screen, font, bookingSeats(b), 1120.f, mid, 16, pal::mist);
                drawTextMid(screen, font, formatMoney(b.totalFare), 1290.f, mid, 16);
                drawTextMid(screen, font, b.status, 1440.f, mid, 15,
                    b.status == "Active" ? pal::teal : pal::rose, true);
            }
            if (matchingCount == 0)
            {
                drawCenteredText(screen, font,
                    bookingSearch.empty()
                    ? "No bookings have been made yet."
                    : "No bookings found for this passenger.",
                    { 480, 400, 1100, 60 }, 19, pal::mist);
            }
        }
        else if (adminSection == AdminSection::Reports)
        {
            drawText(screen, font, "Booking and Revenue Report", 490.f, 166.f, 30,
                pal::goldBright, true);

            const std::string headings[5] =
            { "ROUTE", "ACTIVE BOOKINGS", "SEATS SOLD", "REVENUE", "FREE SEATS" };
            const float xs[5] = { 500, 820, 1040, 1230, 1430 };
            drawAdminTableHeader(screen, font, headings, xs, 5);

            int totalBookings = 0;
            int totalSeats = 0;
            float totalRevenue = 0.f;
            for (int i = 0; i < routeCount; ++i)
            {
                int count = 0;
                int seats = 0;
                float revenue = 0.f;
                for (int k = 0; k < bookingCount; ++k)
                    if (bookings[k].routeId == routes[i].routeId &&
                        bookings[k].status == "Active")
                    {
                        ++count;
                        seats += bookings[k].numberOfSeats;
                        revenue += bookings[k].totalFare;
                    }
                totalBookings += count;
                totalSeats += seats;
                totalRevenue += revenue;

                float y = 308.f + i * 50.f;
                float mid = y + 22.f;
                if (i % 2 == 0)
                    drawRounded(screen, { 480.f, y, 1100.f, 44.f }, 12.f,
                        sf::Color(255, 255, 255, 14));
                drawTextMid(screen, font, routes[i].to, 500.f, mid, 18, pal::cream, true);
                drawTextMid(screen, font, std::to_string(count), 820.f, mid, 18);
                drawTextMid(screen, font, std::to_string(seats), 1040.f, mid, 18);
                drawTextMid(screen, font, formatMoney(revenue), 1230.f, mid, 18, pal::goldBright);
                drawTextMid(screen, font, std::to_string(countFreeSeats(routes[i].routeId)),
                    1430.f, mid, 18, pal::teal);
            }

            drawGradientH(screen, { 490.f, 572.f, 1080.f, 1.5f },
                withAlpha(pal::gold, 30), withAlpha(pal::gold, 170));
            drawTextMid(screen, font, "TOTAL", 500.f, 604.f, 19, pal::gold, true);
            drawTextMid(screen, font, std::to_string(totalBookings), 820.f, 604.f, 19,
                pal::cream, true);
            drawTextMid(screen, font, std::to_string(totalSeats), 1040.f, 604.f, 19,
                pal::cream, true);
            drawTextMid(screen, font, formatMoney(totalRevenue), 1230.f, 604.f, 19,
                pal::goldBright, true);

            int cancelled = 0;
            for (int k = 0; k < bookingCount; ++k)
                if (bookings[k].status == "Cancelled")
                    ++cancelled;
            drawTextMid(screen, font,
                "Cancelled bookings: " + std::to_string(cancelled) +
                " ", 500.f, 660.f, 15, pal::mist);
        }
        else
        {
            drawText(screen, font, "Settings", 490.f, 166.f, 30, pal::goldBright, true);
            drawTextMid(screen, font, "Registered passengers: " + std::to_string(userCount),
                510.f, 280.f, 19);
            drawTextMid(screen, font, "Routes loaded: " + std::to_string(routeCount) +
                " of " + std::to_string(MAX_ROUTES), 510.f, 330.f, 19);
            drawTextMid(screen, font, "Bookings on file: " + std::to_string(bookingCount),
                510.f, 380.f, 19);
            
        }

        if (!statusMessage.empty())
            drawTextMid(screen, font, statusMessage, 500.f, 765.f, 15,
                statusMessage.find("rror") != std::string::npos ||
                statusMessage.find("must") != std::string::npos ||
                statusMessage.find("limit") != std::string::npos
                ? pal::alert : pal::teal);
    }
    void drawCurrentScreenInternal(
        sf::RenderWindow& screen,
        const sf::Font& font
    )
    {
        const sf::Vector2i pixel = sf::Mouse::getPosition(screen);
        mousePos = { static_cast<float>(pixel.x), static_cast<float>(pixel.y) };

        switch (currentScreen)
        {
        case ScreenState::Home:
            drawHomeScreen(screen, font);
            break;
        case ScreenState::PassengerLogin:
            drawLoginScreen(screen, font);
            break;
        case ScreenState::PassengerRegistration:
            drawRegistrationScreen(screen, font);
            break;
        case ScreenState::RouteSelection:
            drawRouteSelectionScreen(screen, font);
            break;
        case ScreenState::SeatSelection:
            drawSeatSelectionScreen(screen, font);
            break;
        case ScreenState::Ticket:
            drawTicketScreen(screen, font);
            break;
        case ScreenState::MyBookings:
            drawMyBookingsScreen(screen, font);
            break;
        case ScreenState::AdminLogin:
            drawAdminLoginScreen(screen, font);
            break;
        case ScreenState::AdminDashboard:
            drawAdminDashboard(screen, font);
            break;
        }

        // The conductor is drawn last so his bubble is never covered.
        drawGuide(screen, font);
    }
   // Moves to another screen. Going Home also logs the user out.
    void goTo(ScreenState next)
    {
        currentScreen = next;
        activeField = InputField::None;
        statusMessage.clear();
        ticketActionMessage.clear();
        pendingCancelTicket = -1;
        routeFormOpen = false;
        guideVisible = false;
        if (next == ScreenState::MyBookings)
            bookingScrollOffset = 0;
        if (next == ScreenState::Home)
        {
            currentUserId = -1;
            currentUserName.clear();
            isStudent = false;
            isWomanOrChild = false;
            loginUsername.clear();
            loginPassword.clear();
            adminUsername.clear();
            adminPassword.clear();
            clearSeatSelection();
        }
    }

    void submitLogin()
    {
        if (loginUsername.empty() || loginPassword.empty())
        {
            statusMessage = "Enter your username and password.";
            return;
        }
        const int id = login(loginUsername, loginPassword, "passenger");
        if (id < 0)
        {
            statusMessage = "Incorrect username or password.";
            return;
        }
        currentUserId = id;
        currentUserName = passengerNameById(id);
        isStudent = false;
        isWomanOrChild = false;
        loginPassword.clear();
        selectedRoute = 0;
        clearSeatSelection();
        goTo(ScreenState::RouteSelection);
        showGuideMessage("Welcome aboard, " + currentUserName + "!");
    }

    void submitRegistration()
    {
        if (registerName.empty() || registerUsername.empty() || registerPassword.empty())
        {
            statusMessage = "Please complete all fields.";
            return;
        }
        const int id = registerPassenger(registerName, registerUsername, registerPassword);
        if (id == -1)
        {
            statusMessage = "Fields cannot be empty or contain commas.";
            return;
        }
        if (id == -2)
        {
            statusMessage = "That username is already taken.";
            return;
        }
        if (id == -3)
        {
            statusMessage = "No space left for more users.";
            return;
        }

        // Registered: go back to the login screen so the passenger signs in.
        const std::string chosenUsername = registerUsername;
        registerName.clear();
        registerUsername.clear();
        registerPassword.clear();
        goTo(ScreenState::PassengerLogin);
        loginUsername = chosenUsername;
        activeField = InputField::LoginPassword;
        statusMessage = "Registration successful. Please log in.";
        showGuideMessage("Registered! Now log in to board.");
    }

    void submitAdminLogin()
    {
        if (adminUsername.empty() || adminPassword.empty())
        {
            statusMessage = "Enter the administrator credentials.";
            return;
        }
        if (login(adminUsername, adminPassword, "admin") < 0)
        {
            statusMessage = "Incorrect administrator username or password.";
            return;
        }
        adminPassword.clear();
        goTo(ScreenState::AdminDashboard);
        adminSection = AdminSection::RouteOverview;
        showGuideMessage("Stationmaster on duty. All systems normal.");
    }

    void confirmBooking()
    {
        const int routeIndex = safeRouteIndex();
        if (routeIndex < 0)
        {
            statusMessage = "No routes are available.";
            return;
        }

        int rows[MAX_SEATS_PER_BOOKING];
        int cols[MAX_SEATS_PER_BOOKING];
        int count = 0;
        for (int row = 0; row < 10; ++row)
            for (int col = 0; col < 4; ++col)
                if (selectedSeats[row][col] && count < MAX_SEATS_PER_BOOKING)
                {
                    rows[count] = row;
                    cols[count] = col;
                    ++count;
                }
        if (count == 0)
        {
            statusMessage = "Select at least one available seat.";
            return;
        }

        const int ticket = reserveSeats(currentUserId, routes[routeIndex].routeId,
            rows, cols, count, isStudent, isWomanOrChild);
        if (ticket < 0)
        {
            statusMessage = "Booking failed. Please check your seats and try again.";
            return;
        }

        saveAllData();
        viewedBooking = findBookingIndex(ticket);
        clearSeatSelection();
        goTo(ScreenState::Ticket);
        showGuideMessage("Booking confirmed! Enjoy the ride.");
    }

    void cancelMyBooking(int ticket)
    {
        const int index = findBookingIndex(ticket);
        pendingCancelTicket = -1;
        if (index < 0)
            return;

        const float refund = calculateRefund(bookings[index].totalFare);
        if (cancelBooking(ticket))
        {
            saveAllData();
            statusMessage = "Ticket " + std::to_string(ticket) +
                " cancelled. Refund: " + formatMoney(refund) + " credits (80%).";
            showGuideMessage("Booking cancelled. Your refund is on its way.");
        }
        else
            statusMessage = "That booking could not be cancelled.";
    }

    void printTicket()
    {
        if (viewedBooking < 0 || viewedBooking >= bookingCount)
            return;
        const Booking& b = bookings[viewedBooking];
        const int routeIndex = findRouteIndex(b.routeId);
        const std::string fileName = "ticket_" + std::to_string(b.ticketNo) + ".txt";

        std::ofstream file(fileName);
        if (!file.is_open())
        {
            ticketActionMessage = "Could not save the ticket file.";
            return;
        }
        file << "GALAXY EXPRESS - BOARDING PASS\n"
            << "------------------------------\n"
            << "Ticket No : " << b.ticketNo << "\n"
            << "Passenger : " << passengerNameById(b.passengerId) << "\n"
            << "Route     : " << (routeIndex < 0 ? "-" : routes[routeIndex].from + " to " +
                routes[routeIndex].to) << "\n"
            << "Departure : " << (routeIndex < 0 ? "-" : routes[routeIndex].departureTime +
                "  (Bus " + routes[routeIndex].busNumber + ")") << "\n"
            << "Seats     : " << bookingSeats(b) << "\n"
            << "Fare      : " << formatMoney(b.totalFare) << " credits\n"
            << "Status    : " << b.status << "\n";
        ticketActionMessage = "Ticket saved as " + fileName;
    }

    // ---- admin route form ----

    bool isCleanText(const std::string& text)
    {
        return !text.empty() && text.find(',') == std::string::npos;
    }

    bool isTimeText(const std::string& text)
    {
        if (text.size() != 5 || text[2] != ':')
            return false;
        for (int i : { 0, 1, 3, 4 })
            if (text[i] < '0' || text[i] > '9')
                return false;
        const int hours = (text[0] - '0') * 10 + (text[1] - '0');
        const int minutes = (text[3] - '0') * 10 + (text[4] - '0');
        return hours < 24 && minutes < 60;
    }

    bool isPositiveNumber(const std::string& text)
    {
        if (text.empty())
            return false;
        int dots = 0;
        for (char c : text)
        {
            if (c == '.')
                ++dots;
            else if (c < '0' || c > '9')
                return false;
        }
        return dots <= 1 && text != "." && std::atof(text.c_str()) > 0.0;
    }

    void openRouteForm(int index)
    {
        if (index < 0 && routeCount >= MAX_ROUTES)
        {
            statusMessage = "Route limit reached: only " + std::to_string(MAX_ROUTES) +
                " routes are supported.";
            return;
        }
        routeFormOpen = true;
        routeFormIndex = index;
        statusMessage.clear();
        if (index >= 0)
        {
            editDestination = routes[index].to;
            editTime = routes[index].departureTime;
            editBus = routes[index].busNumber;
            editDistance = formatNumber(routes[index].distance);
            editRate = formatNumber(routes[index].rate);
        }
        else
        {
            editDestination.clear();
            editTime.clear();
            editBus.clear();
            editDistance.clear();
            editRate.clear();
        }
        activeField = InputField::EditDestination;
    }

    void saveRouteForm()
    {
        if (!isCleanText(editDestination) || !isCleanText(editBus))
        {
            statusMessage = "Error: destination and bus number must be filled in, without commas.";
            return;
        }
        if (!isTimeText(editTime))
        {
            statusMessage = "Error: departure time must look like 08:30.";
            return;
        }
        if (!isPositiveNumber(editDistance) || !isPositiveNumber(editRate))
        {
            statusMessage = "Error: distance and rate must be numbers above zero.";
            return;
        }

        const float distance = static_cast<float>(std::atof(editDistance.c_str()));
        const float rate = static_cast<float>(std::atof(editRate.c_str()));

        if (routeFormIndex >= 0)
        {
            Route& r = routes[routeFormIndex];
            r.to = editDestination;
            r.departureTime = editTime;
            r.busNumber = editBus;
            r.distance = distance;
            r.rate = rate;
            r.fare = distance * rate;
            statusMessage = "Route updated.";
        }
        else
        {
            if (routeCount >= MAX_ROUTES)
            {
                statusMessage = "Route limit reached.";
                return;
            }
            // Route IDs must stay between 1 and MAX_ROUTES (they index the seat maps).
            int newId = 1;
            while (findRouteIndex(newId) != -1)
                ++newId;

            Route& r = routes[routeCount];
            r.routeId = newId;
            r.from = "Galaxy Central Terminal";
            r.to = editDestination;
            r.departureTime = editTime;
            r.busNumber = editBus;
            r.seats = ROWS * COLS;
            r.distance = distance;
            r.rate = rate;
            r.fare = distance * rate;
            ++routeCount;
            statusMessage = "Route added.";
        }

        saveRoutes();
        routeFormOpen = false;
        activeField = InputField::None;
    }
    void addCharacter(std::string& target, char32_t unicode, std::size_t maxLength)
    {
        if (unicode >= 32 && unicode <= 126 && target.size() < maxLength)
            target += static_cast<char>(unicode);
    }

    void addNumberCharacter(std::string& target, char32_t unicode, std::size_t maxLength)
    {
        if ((unicode >= '0' && unicode <= '9') || unicode == '.')
            addCharacter(target, unicode, maxLength);
    }

    void removeLastCharacter(std::string& target)
    {
        if (!target.empty())
            target.pop_back();
    }

    void cycleField()
    {
        switch (currentScreen)
        {
        case ScreenState::PassengerLogin:
            activeField = activeField == InputField::LoginUsername
                ? InputField::LoginPassword : InputField::LoginUsername;
            break;
        case ScreenState::AdminLogin:
            activeField = activeField == InputField::AdminUsername
                ? InputField::AdminPassword : InputField::AdminUsername;
            break;
        case ScreenState::PassengerRegistration:
        {
            const InputField order[3] = { InputField::RegisterName,
                InputField::RegisterUsername, InputField::RegisterPassword };
            int next = 0;
            for (int i = 0; i < 3; ++i)
                if (order[i] == activeField)
                    next = (i + 1) % 3;
            activeField = order[next];
            break;
        }
        case ScreenState::AdminDashboard:
        {
            if (!routeFormOpen)
                break;
            const InputField order[5] = { InputField::EditDestination,
                InputField::EditTime, InputField::EditBus, InputField::EditDistance,
                InputField::EditRate };
            int next = 0;
            for (int i = 0; i < 5; ++i)
                if (order[i] == activeField)
                    next = (i + 1) % 5;
            activeField = order[next];
            break;
        }
        default:
            break;
        }
    }

    void handleMouseClick(
        sf::RenderWindow& screen,
        float x,
        float y
    )
    {
        // The conductor and his bell work on every screen.
        if (guideVisible)
        {
            if (contains(x, y, bellHit))
            {
                showGuideMessage("Ding ding! All aboard the Galaxy Express!");
                return;
            }
            if (contains(x, y, conductorHit))
            {
                speechOverride = quips[quipIndex];
                speechOverrideUntil = now() + 4.5f;
                quipIndex = (quipIndex + 1) % 6;
                return;
            }
        }

        switch (currentScreen)
        {
        case ScreenState::Home:
            if (contains(x, y, { 1160, 335, 380, 65 }))
                goTo(ScreenState::PassengerLogin);
            else if (contains(x, y, { 1160, 420, 380, 65 }))
                goTo(ScreenState::PassengerRegistration);
            else if (contains(x, y, { 1160, 505, 380, 65 }))
                goTo(ScreenState::AdminLogin);
            else if (contains(x, y, { 1160, 590, 380, 65 }))
                screen.close();
            break;

        case ScreenState::PassengerLogin:
            if (contains(x, y, { 965, 335, 520, 64 }))
                activeField = InputField::LoginUsername;
            else if (contains(x, y, { 965, 455, 520, 64 }))
                activeField = InputField::LoginPassword;
            else if (contains(x, y, { 1035, 585, 380, 70 }))
                submitLogin();
            else if (contains(x, y, { 1110, 690, 230, 56 }))
                goTo(ScreenState::Home);
            else
                activeField = InputField::None;
            break;

        case ScreenState::PassengerRegistration:
            if (contains(x, y, { 940, 285, 520, 52 }))
                activeField = InputField::RegisterName;
            else if (contains(x, y, { 940, 380, 520, 52 }))
                activeField = InputField::RegisterUsername;
            else if (contains(x, y, { 940, 475, 520, 52 }))
                activeField = InputField::RegisterPassword;
            else if (contains(x, y, { 1060, 615, 250, 55 }))
                submitRegistration();
            else if (contains(x, y, { 1330, 615, 180, 55 }))
                goTo(ScreenState::Home);
            else
                activeField = InputField::None;
            break;

        case ScreenState::RouteSelection:
            for (int i = 0; i < routeCount; ++i)
            {
                if (contains(x, y, routeCardRect(i, routeCount)))
                {
                    if (selectedRoute != i)
                        clearSeatSelection();
                    selectedRoute = i;
                    break;
                }
            }
            if (contains(x, y, { 100, 775, 190, 58 }))
                goTo(ScreenState::Home);
            else if (contains(x, y, { 700, 775, 300, 58 }))
                goTo(ScreenState::MyBookings);
            else if (contains(x, y, { 1400, 775, 200, 58 }))
            {
                if (routeCount > 0)
                    goTo(ScreenState::SeatSelection);
            }
            break;

        case ScreenState::SeatSelection:
            if (contains(x, y, { 105, 775, 190, 58 }))
                goTo(ScreenState::RouteSelection);
            else if (contains(x, y, { 1400, 775, 200, 58 }))
                confirmBooking();
            else if (contains(x, y, chipStudent))
                isStudent = true;
            else if (contains(x, y, chipGeneral))
                isStudent = false;
            else if (contains(x, y, chipWoman))
            {
                isWomanOrChild = true;
                statusMessage.clear();
            }
            else if (contains(x, y, chipOther))
            {
                isWomanOrChild = false;
                for (int row = 0; row < 2; ++row)
                    for (int col = 0; col < 4; ++col)
                        selectedSeats[row][col] = false;
                updateSeatCount();
            }
            else
            {
                const int routeIndex = safeRouteIndex();
                if (routeIndex < 0)
                    break;
                const int routeId = routes[routeIndex].routeId;
                for (int row = 0; row < 10; ++row)
                {
                    for (int col = 0; col < 4; ++col)
                    {
                        if (!contains(x, y, seatRect(row, col)))
                            continue;
                        if (!isSeatFree(routeId, row, col))
                            statusMessage = "That seat is already booked.";
                        else if (seatReserved(row))
                            statusMessage = "Rows 1 and 2 are reserved for women and children.";
                        else if (selectedSeats[row][col])
                        {
                            selectedSeats[row][col] = false;
                            statusMessage.clear();
                        }
                        else if (selectedSeatCount < MAX_SEATS_PER_BOOKING)
                        {
                            selectedSeats[row][col] = true;
                            statusMessage.clear();
                        }
                        else
                            statusMessage = "You can choose up to four seats.";
                        updateSeatCount();
                    }
                }
            }
            break;

        case ScreenState::Ticket:
            if (contains(x, y, { 335, 755, 240, 60 }))
                printTicket();
            else if (contains(x, y, { 595, 755, 240, 60 }))
                goTo(ScreenState::MyBookings);
            else if (contains(x, y, { 855, 755, 300, 60 }))
                goTo(ScreenState::RouteSelection);   // stays logged in
            else if (contains(x, y, { 1175, 755, 190, 60 }))
                goTo(ScreenState::Home);
            break;

        case ScreenState::MyBookings:
        {
            if (contains(x, y, { 130, 710, 230, 60 }))
            {
                goTo(ScreenState::Home);
                break;
            }
            if (contains(x, y, { 1240, 710, 330, 60 }))
            {
                goTo(ScreenState::RouteSelection);
                break;
            }
            int mine[INITIAL_BOOKING_CAPACITY];
            const int mineCount = collectMyBookings(mine, INITIAL_BOOKING_CAPACITY);

            const int maxScroll = std::max(0, mineCount - maxVisibleBookings);
            bookingScrollOffset = std::clamp(bookingScrollOffset, 0, maxScroll);

            const int first = maxScroll - bookingScrollOffset;
            for (int v = 0; v < std::min(mineCount, maxVisibleBookings); ++v)
            {
                const int index = mine[first + v];
                if (contains(x, y, bookingViewRect(v)))
                {
                    viewedBooking = index;
                    goTo(ScreenState::Ticket);
                    break;
                }
                if (bookings[index].status == "Active" &&
                    contains(x, y, bookingCancelRect(v)))
                {
                    // First click asks "Sure?", second click cancels.
                    if (pendingCancelTicket == bookings[index].ticketNo)
                        cancelMyBooking(bookings[index].ticketNo);
                    else
                    {
                        pendingCancelTicket = bookings[index].ticketNo;
                        statusMessage.clear();
                    }
                    break;
                }
            }
            break;
        }

        case ScreenState::AdminLogin:
            if (contains(x, y, { 970, 345, 510, 62 }))
                activeField = InputField::AdminUsername;
            else if (contains(x, y, { 970, 460, 510, 62 }))
                activeField = InputField::AdminPassword;
            else if (contains(x, y, { 1040, 585, 370, 65 }))
                submitAdminLogin();
            else if (contains(x, y, { 1120, 680, 220, 55 }))
                goTo(ScreenState::Home);
            else
                activeField = InputField::None;
            break;

        case ScreenState::AdminDashboard:
            if (contains(x, y, { 105, 190, 270, 60 }))
            {
                adminSection = AdminSection::ManageRoutes;
                routeFormOpen = false;
                statusMessage.clear();
            }
            else if (contains(x, y, { 105, 280, 270, 60 }))
            {
                adminSection = AdminSection::ViewBookings;
                routeFormOpen = false;
                statusMessage.clear();
            }
            else if (contains(x, y, { 105, 370, 270, 60 }))
            {
                adminSection = AdminSection::Reports;
                routeFormOpen = false;
                statusMessage.clear();
            }
            else if (contains(x, y, { 105, 460, 270, 60 }))
            {
                adminSection = AdminSection::Settings;
                routeFormOpen = false;
                statusMessage.clear();
            }
            else if (contains(x, y, { 105, 675, 270, 60 }))
                goTo(ScreenState::Home);
            else if ((adminSection == AdminSection::ManageRoutes ||
                adminSection == AdminSection::RouteOverview) && routeFormOpen)
            {
                if (contains(x, y, formDestination))
                    activeField = InputField::EditDestination;
                else if (contains(x, y, formTime))
                    activeField = InputField::EditTime;
                else if (contains(x, y, formBus))
                    activeField = InputField::EditBus;
                else if (contains(x, y, formDistance))
                    activeField = InputField::EditDistance;
                else if (contains(x, y, formRate))
                    activeField = InputField::EditRate;
                else if (contains(x, y, formSave))
                    saveRouteForm();
                else if (contains(x, y, formCancel))
                {
                    routeFormOpen = false;
                    activeField = InputField::None;
                    statusMessage.clear();
                }
            }
            else if (adminSection == AdminSection::ViewBookings)
            {
                if (contains(x, y, { 1050, 155, 500, 55 }))
                    activeField = InputField::BookingSearch;
                else
                    activeField = InputField::None;
            }
            else if (adminSection == AdminSection::ManageRoutes ||
                adminSection == AdminSection::RouteOverview)
            {
                if (contains(x, y, { 1400, 165, 180, 52 }))
                    openRouteForm(-1);
                else
                    for (int i = 0; i < routeCount; ++i)
                        if (contains(x, y, routeEditRect(i)))
                        {
                            openRouteForm(i);
                            break;
                        }
            }
            break;
        }
    }

    void handleTextInput(const sf::Event::TextEntered& textEvent)
    {
        char32_t unicode = textEvent.unicode;
        switch (activeField)
        {
        case InputField::LoginUsername:
            addCharacter(loginUsername, unicode, 30);
            break;
        case InputField::LoginPassword:
            addCharacter(loginPassword, unicode, 30);
            break;
        case InputField::RegisterName:
            addCharacter(registerName, unicode, 40);
            break;
        case InputField::RegisterUsername:
            addCharacter(registerUsername, unicode, 30);
            break;
        case InputField::RegisterPassword:
            addCharacter(registerPassword, unicode, 30);
            break;
        case InputField::RegisterAge:
            if (unicode >= '0' && unicode <= '9')
                addCharacter(registerAge, unicode, 3);
            break;
        case InputField::AdminUsername:
            addCharacter(adminUsername, unicode, 30);
            break;
        case InputField::AdminPassword:
            addCharacter(adminPassword, unicode, 30);
            break;
        case InputField::EditDestination:
            addCharacter(editDestination, unicode, 30);
            break;
        case InputField::EditTime:
            if ((unicode >= '0' && unicode <= '9') || unicode == ':')
                addCharacter(editTime, unicode, 5);
            break;
        case InputField::EditBus:
            addCharacter(editBus, unicode, 12);
            break;
        case InputField::EditDistance:
            addNumberCharacter(editDistance, unicode, 8);
            break;
        case InputField::EditRate:
            addNumberCharacter(editRate, unicode, 8);
            break;
        case InputField::BookingSearch:
            addCharacter(bookingSearch, unicode, 40);
            break;
        case InputField::None:
            break;
        }
    }

    void handleBackspace()
    {
        switch (activeField)
        {
        case InputField::LoginUsername: removeLastCharacter(loginUsername); break;
        case InputField::LoginPassword: removeLastCharacter(loginPassword); break;
        case InputField::RegisterName: removeLastCharacter(registerName); break;
        case InputField::RegisterUsername: removeLastCharacter(registerUsername); break;
        case InputField::RegisterPassword: removeLastCharacter(registerPassword); break;
        case InputField::RegisterAge: removeLastCharacter(registerAge); break;
        case InputField::AdminUsername: removeLastCharacter(adminUsername); break;
        case InputField::AdminPassword: removeLastCharacter(adminPassword); break;
        case InputField::EditDestination: removeLastCharacter(editDestination); break;
        case InputField::EditTime: removeLastCharacter(editTime); break;
        case InputField::EditBus: removeLastCharacter(editBus); break;
        case InputField::EditDistance: removeLastCharacter(editDistance); break;
        case InputField::EditRate: removeLastCharacter(editRate); break;
        case InputField::BookingSearch:removeLastCharacter(bookingSearch); break;
        case InputField::None: break;
        }
    }

    void handleEnter()
    {
        switch (currentScreen)
        {
        case ScreenState::PassengerLogin: submitLogin(); break;
        case ScreenState::PassengerRegistration: submitRegistration(); break;
        case ScreenState::AdminLogin: submitAdminLogin(); break;
        case ScreenState::AdminDashboard:
            if (routeFormOpen)
                saveRouteForm();
            break;
        default: break;
        }
    }
}
void drawCurrentScreen(sf::RenderWindow& screen, const sf::Font& font)
{
    drawCurrentScreenInternal(screen, font);
}

void handleWindowEvents(sf::RenderWindow& screen)
{
    while (auto event = screen.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            screen.close();
            continue;
        }
        if (auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>())
        {
            if (currentScreen == ScreenState::MyBookings)
            {
                int mine[INITIAL_BOOKING_CAPACITY];
                const int mineCount = collectMyBookings(mine, INITIAL_BOOKING_CAPACITY);
                const int maxScroll = std::max(0, mineCount - maxVisibleBookings);

                if (wheel->delta < 0)
                    bookingScrollOffset = std::min(bookingScrollOffset + 1, maxScroll);
                else if (wheel->delta > 0)
                    bookingScrollOffset = std::max(bookingScrollOffset - 1, 0);
            }
        }
        if (auto* mouse = event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (mouse->button == sf::Mouse::Button::Left)
            {
                float x = static_cast<float>(mouse->position.x);
                float y = static_cast<float>(mouse->position.y);
                handleMouseClick(screen, x, y);
            }
        }

        if (auto* textEvent = event->getIf<sf::Event::TextEntered>())
            handleTextInput(*textEvent);

        if (auto* keyEvent = event->getIf<sf::Event::KeyPressed>())
        {
            if (keyEvent->code == sf::Keyboard::Key::Backspace)
                handleBackspace();
            else if (keyEvent->code == sf::Keyboard::Key::Enter)
                handleEnter();
            else if (keyEvent->code == sf::Keyboard::Key::Tab)
                cycleField();
        }
    }
}
