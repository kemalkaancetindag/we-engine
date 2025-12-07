#include <SDL.h>
#include <SDL_opengl.h>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>

// Very tiny config structure
struct Config
{
    float clearR = 0.2f;
    float clearG = 0.1f;
    float clearB = 0.3f;
    bool debug = true;
};

bool read_config(const std::string& path, Config& outConfig)
{
    std::ifstream f(path);
    if (!f.is_open())
    {
        std::cerr << "Failed to open config file: " << path << "\n";
        return false;
    }

    std::string content((std::istreambuf_iterator<char>(f)),
                        std::istreambuf_iterator<char>());

    // Find "clear_color": [r, g, b]
    auto pos = content.find("clear_color");
    if (pos != std::string::npos)
    {
        auto bracketPos = content.find('[', pos);
        auto endBracket = content.find(']', bracketPos);
        if (bracketPos != std::string::npos && endBracket != std::string::npos)
        {
            std::string arr = content.substr(bracketPos + 1, endBracket - bracketPos - 1);
            std::vector<float> vals;
            size_t start = 0;

            while (true)
            {
                size_t comma = arr.find(',', start);
                std::string token = (comma == std::string::npos)
                    ? arr.substr(start)
                    : arr.substr(start, comma - start);

                try
                {
                    float v = std::stof(token);
                    vals.push_back(v);
                }
                catch (...) {}

                if (comma == std::string::npos)
                    break;
                start = comma + 1;
            }

            if (vals.size() >= 3)
            {
                outConfig.clearR = vals[0];
                outConfig.clearG = vals[1];
                outConfig.clearB = vals[2];
            }
        }
    }

    // Find "debug": true/false
    auto dbgPos = content.find("\"debug\"");
    if (dbgPos != std::string::npos)
    {
        auto colon = content.find(':', dbgPos);
        auto valueStart = content.find_first_not_of(" \t\n", colon + 1);
        if (valueStart != std::string::npos)
        {
            if (content.compare(valueStart, 4, "true") == 0)
                outConfig.debug = true;
            else if (content.compare(valueStart, 5, "false") == 0)
                outConfig.debug = false;
        }
    }

    std::cout << "Config loaded: clear=("
              << outConfig.clearR << ", "
              << outConfig.clearG << ", "
              << outConfig.clearB << "), debug="
              << (outConfig.debug ? "true" : "false") << "\n";

    return true;
}

// Very tiny “button” data (in screen pixels)
struct Button
{
    int x, y, w, h;
    bool hovered = false;
    bool pressed = false;
};

bool button_handle_event(Button& btn, const SDL_Event& e)
{
    bool clicked = false;

    if (e.type == SDL_MOUSEMOTION)
    {
        int mx = e.motion.x;
        int my = e.motion.y;
        btn.hovered = (mx >= btn.x && mx <= btn.x + btn.w &&
                       my >= btn.y && my <= btn.y + btn.h);
    }
    else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
    {
        int mx = e.button.x;
        int my = e.button.y;
        bool inside = (mx >= btn.x && mx <= btn.x + btn.w &&
                       my >= btn.y && my <= btn.y + btn.h);
        btn.pressed = inside;
        if (inside) clicked = true;
    }
    else if (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_LEFT)
    {
        btn.pressed = false;
    }

    return clicked;
}

// Helper: convert screen-space rect to NDC (for a simple 2D quad)
void rect_to_ndc(int winW, int winH, int x, int y, int w, int h,
                 float& x0, float& y0, float& x1, float& y1)
{
    // SDL origin is top-left, OpenGL NDC is center with y-up.

    float left   =  (2.0f * x) / winW - 1.0f;
    float right  =  (2.0f * (x + w)) / winW - 1.0f;
    float top    =  1.0f - (2.0f * y) / winH;
    float bottom =  1.0f - (2.0f * (y + h)) / winH;

    x0 = left;
    x1 = right;
    y0 = bottom;
    y1 = top;
}

int main(int, char**)
{
    const int width = 800;
    const int height = 600;

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        std::cerr << "SDL_Init error: " << SDL_GetError() << "\n";
        return 1;
    }

    // Request an OpenGL 3.3 core context (you can tweak this)
    //SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    //SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    //SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    SDL_Window* window = SDL_CreateWindow(
        "we_engine OpenGL + SDL2",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    if (!window)
    {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext)
    {
        std::cerr << "SDL_GL_CreateContext error: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_GL_SetSwapInterval(1); // vsync

    // Basic GL state
    glViewport(0, 0, width, height);

    // TODO: set up VAO/VBO + shaders once (for now we’ll use glBegin/glEnd if compat profile,
    // or you can plug in your proper Renderer2D here)

    // Hot reload setup
    const std::string configPath = "assets/config.json";
    Config config{};
    read_config(configPath, config);

    std::filesystem::file_time_type lastWriteTime;
    if (std::filesystem::exists(configPath))
    {
        lastWriteTime = std::filesystem::last_write_time(configPath);
    }

    // Simple UI button (in top-left)
    Button spawnButton{ 20, 20, 150, 40 };

    bool running = true;
    int winW = width;
    int winH = height;

    while (running)
    {
        // 1) Handle events
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
                running = false;

            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)
                running = false;

            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
            {
                winW = e.window.data1;
                winH = e.window.data2;
                glViewport(0, 0, winW, winH);
            }

            if (button_handle_event(spawnButton, e))
            {
                std::cout << "Spawn button clicked!\n";
                // later: spawn ECS entity here
            }
        }

        // 2) Check config file for changes (hot reload)
        if (std::filesystem::exists(configPath))
        {
            auto currentWriteTime = std::filesystem::last_write_time(configPath);
            if (currentWriteTime != lastWriteTime)
            {
                lastWriteTime = currentWriteTime;
                std::cout << "Config file changed, reloading...\n";
                read_config(configPath, config);
            }
        }

        // 3) Clear using config color
        glClearColor(config.clearR, config.clearG, config.clearB, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // 4) Render a simple “game object” as a rectangle
        // For now, we’ll use NDC coordinates directly (center of screen square)
        glBegin(GL_QUADS); // NOTE: only works if you used COMPAT profile; for core profile, replace with proper VAO/VBO draw
        glColor3f(0.2f, 0.8f, 0.3f); // game object color
        glVertex2f(-0.1f, -0.1f);
        glVertex2f( 0.1f, -0.1f);
        glVertex2f( 0.1f,  0.1f);
        glVertex2f(-0.1f,  0.1f);
        glEnd();

        // 5) Render UI button as a rectangle in screen space converted to NDC
        if (config.debug)
        {
            float x0, y0, x1, y1;
            rect_to_ndc(winW, winH,
                        spawnButton.x, spawnButton.y,
                        spawnButton.w, spawnButton.h,
                        x0, y0, x1, y1);

            float r = 1.0f, g = 1.0f, b = 1.0f;
            if (spawnButton.hovered) { r = 0.8f; g = 0.8f; b = 0.2f; }
            if (spawnButton.pressed) { r = 0.6f; g = 0.6f; b = 0.1f; }

            glBegin(GL_LINE_LOOP);
            glColor3f(r, g, b);
            glVertex2f(x0, y0);
            glVertex2f(x1, y0);
            glVertex2f(x1, y1);
            glVertex2f(x0, y1);
            glEnd();
        }

        // 6) Present
        SDL_GL_SwapWindow(window);
    }

    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
