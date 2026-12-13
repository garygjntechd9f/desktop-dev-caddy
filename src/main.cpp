#include <cstdio>

#include <optional>
#include <filesystem>
#include <iostream>

#include <CLI/CLI.hpp>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_opengl.h>

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"

static int RunDemo(SDL_Window* window, SDL_GLContext glContext)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui::GetIO().IniFilename = nullptr;

    if(!ImGui_ImplSDL3_InitForOpenGL(window, glContext))
    {
        std::fputs("Could not initialize the ImGui SDL3 backend.\n", stderr);
        ImGui::DestroyContext();
        return 1;
    }

    if (!ImGui_ImplOpenGL3_Init("#version 130")) 
    {
        std::fputs("Could not initialize the ImGui OpenGL backend.\n", stderr);
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        return 1;
    }

    const SDL_WindowID windowId= SDL_GetWindowID(window);
    const bool hasVSync = SDL_GL_SetSwapInterval(1);
    bool running = true;

    while(running)
    {
        SDL_Event event{};
        while(SDL_PollEvent(&event))
        {
            ImGui_ImplSDL3_ProcessEvent(&event);

            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
                 event.window.windowID == windowId))
            {
                running = false;
                break;
            }
        }

        if (!running) 
        {
            break;
        }

        int width = 0;
        int height = 0;
        if ((SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) ||
            !SDL_GetWindowSizeInPixels(window, &width, &height) ||
            width == 0 || height == 0)
        {
            SDL_Delay(10);
            continue;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGui::ShowDemoWindow();

        ImGui::Render();
        glViewport(0, 0, width, height);
        glClearColor(0.12f, 0.14f, 0.17f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);

        if (!hasVSync) 
        {
            SDL_Delay(16);
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    return 0;
}

int main(int argc, char** argv)
{
    if (argc > 1)
    {
        CLI::App app{"A desktop tookit for developers"};
        app.require_subcommand(0, 1);
        app.set_version_flag("-v, --version", DEV_CADDY_VERSION);

        {
            auto app_json = app.add_subcommand("json", "Process JSON");
            app_json->require_subcommand(1, 1);

            auto json_format = app_json->add_subcommand("format", "format JSON")
                ->alias("fmt");
            json_format->add_option("-i, --input")
                ->check(CLI::TypeValidator<std::filesystem::path>())
                ->required();

            auto json_online = app_json->add_subcommand("oneline", "oneline JSON");
            json_online->add_option("-i, --input")
                ->check(CLI::TypeValidator<std::filesystem::path>())
                ->required();                
        }

        {
            auto app_uuid = app.add_subcommand("uuid", "Process UUID");
            app_uuid->require_subcommand(1, 1);

            auto uuid_generate = app_uuid->add_subcommand("generate", "generate UUID")
                                     ->alias("gen")
                                     ->alias("g");
            uuid_generate->add_option("-c, --count")
                ->check(CLI::TypeValidator<int>())
                ->check(CLI::Range(1, 10))
                ->default_val(1);
        }

        try
        {
            app.parse(argc, argv);

            auto cmds = app.get_subcommands();
            if(cmds.size()!=1)
                return 1;

            auto cmd = cmds.front();
            if(cmd->get_name() == "json")
            {
                auto sub_cmd = cmd->get_subcommands().front();
                if(sub_cmd->get_name() == "format")
                {
                    auto input_opt = sub_cmd->get_option_no_throw("--input");
                    if(!input_opt)
                        return 1;

                    std::cout << cmd->get_name() << " " << sub_cmd->get_name() << " " <<  input_opt->get_name() << " " << input_opt->as<std::filesystem::path>() << std::endl;
                    return 0;

                }
                else if(sub_cmd->get_name() == "oneline")
                {
                    auto input_opt = sub_cmd->get_option_no_throw("--input");
                    if(!input_opt)
                        return 1;

                    std::cout << cmd->get_name() << " " << sub_cmd->get_name() << " " <<  input_opt->get_name() << " " << input_opt->as<std::filesystem::path>() << std::endl;
                    return 0;
                }
                else
                {
                    return 1;
                }
            }
            else if(cmd->get_name() == "uuid")
            {
                auto sub_cmd = cmd->get_subcommands().front();
                if(sub_cmd->get_name() == "generate")
                {
                    auto count_opt = sub_cmd->get_option_no_throw("--count");
                    if(!count_opt)
                        return 1;

                    std::cout << cmd->get_name() << " " << sub_cmd->get_name() << " " <<  count_opt->get_name() << " " << count_opt->as<int>() << std::endl;
                    return 0;
                }
                else
                {
                    return 1;
                }
            }
            else
            {
                return 1;
            }
        }
        catch(const CLI::ParseError& error)
        {
            return app.exit(error) == 0 ? 0 : 2;
        }
    }
    else
    {
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
            return 1;
        }

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

        SDL_Window *window = SDL_CreateWindow(
            "DevCaddy", 1280, 800,
            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);

        if (!window)
        {
            std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
            SDL_Quit();
            return 1;
        }

        SDL_GLContext glContext = SDL_GL_CreateContext(window);
        if (!glContext)
        {
            std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }

        const int result = RunDemo(window, glContext);

        SDL_GL_DestroyContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return result;
    }
}