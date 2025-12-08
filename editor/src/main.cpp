#include <SDL.h>
#include <SDL_opengl.h>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <SDL_ttf.h>
using namespace std;

struct Config
{
    float clearR = 0.2f;
    float clearG = 0.1f;
    float clearB = 0.3f;
    bool debug = true;
};

bool read_config(const string &path, Config &outConfig)
{
    std::ifstream f(path);
    if (!f.is_open())
    {
        std::cerr << "Failed to open config file: " << path << "\n";
        return false;
    }

    string content((std::istreambuf_iterator<char>(f)),
                   std::istreambuf_iterator<char>());

    // Find "clear_color": [r, g, b]
    auto pos = content.find("clear_color");
    if (pos != string::npos)
    {
        auto bracketPos = content.find('[', pos);
        auto endBracket = content.find(']', bracketPos);
        if (bracketPos != string::npos && endBracket != string::npos)
        {
            string arr = content.substr(bracketPos + 1, endBracket - bracketPos - 1);
            std::vector<float> vals;
            size_t start = 0;

            while (true)
            {
                size_t comma = arr.find(',', start);
                string token = (comma == string::npos)
                                   ? arr.substr(start)
                                   : arr.substr(start, comma - start);

                try
                {
                    float v = std::stof(token);
                    vals.push_back(v);
                }
                catch (...)
                {
                }

                if (comma == string::npos)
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
    if (dbgPos != string::npos)
    {
        auto colon = content.find(':', dbgPos);
        auto valueStart = content.find_first_not_of(" \t\n", colon + 1);
        if (valueStart != string::npos)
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

struct Button
{
    int x, y, w, h;
    bool hovered = false;
    bool pressed = false;
    string text = "Bana Bas";
};

struct TextTexture
{
    GLuint texture = 0;
    int w = 0;
    int h = 0;
};

TextTexture create_text_texture(const std::string &text, TTF_Font *font)
{
    TextTexture tt{};

    SDL_Color black = {0, 0, 0, 255};
    SDL_Surface *surface = TTF_RenderUTF8_Blended(font, text.c_str(), black);
    if (!surface)
    {
        std::cerr << "TTF_RenderUTF8_Blended error: " << TTF_GetError() << "\n";
        return tt;
    }

    SDL_Surface *converted = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA8888, 0);
    SDL_FreeSurface(surface);
    if (!converted)
    {
        std::cerr << "SDL_ConvertSurfaceFormat error: " << SDL_GetError() << "\n";
        return tt;
    }

    glGenTextures(1, &tt.texture);
    glBindTexture(GL_TEXTURE_2D, tt.texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);


    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 converted->w, converted->h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, converted->pixels);

    tt.w = converted->w;
    tt.h = converted->h;

    SDL_FreeSurface(converted);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tt;
}

bool button_handle_event(Button &btn, const SDL_Event &e)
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
        if (inside)
            clicked = true;
    }
    else if (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_LEFT)
    {
        btn.pressed = false;
    }

    return clicked;
}

void rect_to_ndc(int winW, int winH, int x, int y, int w, int h,
                 float &x0, float &y0, float &x1, float &y1)
{

    float left = (2.0f * x) / winW - 1.0f;
    float right = (2.0f * (x + w)) / winW - 1.0f;
    float top = 1.0f - (2.0f * y) / winH;
    float bottom = 1.0f - (2.0f * (y + h)) / winH;

    x0 = left;
    x1 = right;
    y0 = bottom;
    y1 = top;
}

int main(int, char **)
{
    const int width = 800;
    const int height = 800;

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        std::cerr << "SDL_Init error: " << SDL_GetError() << "\n";
        return 1;
    }

    if (TTF_Init() != 0)
    {
        std::cerr << "TTF_Init error: " << TTF_GetError() << "\n";
        return 1;
    }

    TTF_Font *font = TTF_OpenFont("assets/fonts/Poppins/Poppins-Black.ttf", 18);
    if (!font)
    {
        std::cerr << "TTF_OpenFont error: " << TTF_GetError() << "\n";
    }

    SDL_Window *window = SDL_CreateWindow(
        "we_engine OpenGL + SDL2",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);

    if (!window)
    {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        std::cerr << "SDL_GL_CreateContext error: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_GL_SetSwapInterval(1); // vsync

    glViewport(0, 0, width, height);

    const string configPath = "assets/config.json";
    Config config{};
    read_config(configPath, config);

    std::filesystem::file_time_type lastWriteTime;
    if (std::filesystem::exists(configPath))
    {
        lastWriteTime = std::filesystem::last_write_time(configPath);
    }

    Button spawnButton{650, 0, 150, 40};
    TextTexture spawnLabel = create_text_texture(spawnButton.text, font);

    bool running = true;
    int winW = width;
    int winH = height;

    while (running)
    {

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
            }
        }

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

        glClearColor(config.clearR, config.clearG, config.clearB, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        if (config.debug)
        {
            float x0, y0, x1, y1;
            rect_to_ndc(winW, winH,
                        spawnButton.x, spawnButton.y,
                        spawnButton.w, spawnButton.h,
                        x0, y0, x1, y1);

          
            glBegin(GL_QUADS);
            glColor3f(1.0f, 1.0f, 1.0f); // white bg
            glVertex2f(x0, y0);
            glVertex2f(x1, y0);
            glVertex2f(x1, y1);
            glVertex2f(x0, y1);
            glEnd();

            
            float r = 1.0f, g = 1.0f, b = 1.0f;
            if (spawnButton.hovered)
            {
                r = 0.8f;
                g = 0.8f;
                b = 0.2f;
            }
            if (spawnButton.pressed)
            {
                r = 0.6f;
                g = 0.6f;
                b = 0.1f;
            }

            glBegin(GL_LINE_LOOP);
            glColor3f(r, g, b);
            glVertex2f(x0, y0);
            glVertex2f(x1, y0);
            glVertex2f(x1, y1);
            glVertex2f(x0, y1);
            glEnd();

            
            if (spawnLabel.texture != 0)
            {
                
                int textX = spawnButton.x + (spawnButton.w - spawnLabel.w) / 2;
                int textY = spawnButton.y + (spawnButton.h - spawnLabel.h) / 2;

                float tx0, ty0, tx1, ty1;
                rect_to_ndc(winW, winH,
                            textX, textY,
                            spawnLabel.w, spawnLabel.h,
                            tx0, ty0, tx1, ty1);

                glEnable(GL_TEXTURE_2D);
                glBindTexture(GL_TEXTURE_2D, spawnLabel.texture);

                glBegin(GL_QUADS);              
                glTexCoord2f(0.0f, 1.0f); 
                glVertex2f(tx0, ty0); 
                glTexCoord2f(1.0f, 1.0f); 
                glVertex2f(tx1, ty0); 
                glTexCoord2f(1.0f, 0.0f); 
                glVertex2f(tx1, ty1); 
                glTexCoord2f(0.0f, 0.0f); 
                glVertex2f(tx0, ty1); 
                glEnd();

                glBindTexture(GL_TEXTURE_2D, 0);
                glDisable(GL_TEXTURE_2D);
            }
        }

        SDL_GL_SwapWindow(window);
    }
    TTF_CloseFont(font);
    TTF_Quit();
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
