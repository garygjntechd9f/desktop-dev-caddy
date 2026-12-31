#include <cstdio>

#include <optional>
#include <filesystem>
#include <memory>
#include <iostream>
#include <unordered_map>

#include <CLI/CLI.hpp>

#include "cmd/cmd_def.h"
#include "cmd/cmd_def_reg.h"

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

template<CmdValueType T>
void BuildCLIOptionDomain(CLI::Option& option, const CmdDomain& domain)
{
    using ValueType = CmdValueType_t<T>;

    assert(T == domain.type);

    option.check(CLI::TypeValidator<ValueType>());

    if (domain.defaultVal)
        option.default_val(std::get<ValueType>(*domain.defaultVal));

    if constexpr (std::is_arithmetic_v<ValueType> && !std::is_same_v<ValueType, bool>)
    {
        if (domain.range)
        {
            option.check(CLI::Range(std::get<ValueType>(domain.range->first), std::get<ValueType>(domain.range->second)));
        }
    }
}

template<std::size_t... I>
constexpr auto MakeDomainBuilders(std::index_sequence<I...>)
{
    return std::array{&BuildCLIOptionDomain<static_cast<CmdValueType>(I)>...};
}

static constexpr auto domainBuilders = MakeDomainBuilders(std::make_index_sequence<std::variant_size_v<CmdValue>>{});

std::shared_ptr<CLI::App> CreateCLI(const std::vector<const CmdDefItem*>& cmd_def_item_grp)
{
    std::unordered_map<std::string, std::shared_ptr<CLI::App>> cmd_map;

    for(auto& item : cmd_def_item_grp)
    {
        if(item->Category() != CmdDefItemCategory::cmd)
            continue;

        const auto& cmd_def_item = std::get<CmdCommandItem>(item->data);

        if(cmd_def_item.body.names.empty())
            continue;

        auto cmd = std::make_shared<CLI::App>(cmd_def_item.body.desc, cmd_def_item.body.names.front());
        cmd_map.emplace(item->id, cmd);

        for (int i = 1; i < cmd_def_item.body.names.size(); ++i)
        {
            cmd->alias(cmd_def_item.body.names.at(i));
        }

        for(auto& param : cmd_def_item.body.parameters)
        {
            if (param.Category() == CmdDefItemCategory::option)
            {
                const auto& cmd_op = std::get<CmdOptionItem>(param.data);

                if (cmd_op.body.names.empty())
                    continue;

                std::string name;
                for (int i = 0; i < cmd_op.body.names.size(); ++i)
                {
                    name.append(cmd_op.body.names.at(i));
                    if (i < cmd_op.body.names.size() - 1)
                        name.append(",");
                }

                auto option = cmd->add_option(name);

                const auto index = static_cast<std::size_t>(cmd_op.body.domain.type);
                if (index >= domainBuilders.size())
                    continue;

                domainBuilders[index](*option, cmd_op.body.domain);

                if (cmd_op.head.required && cmd_op.head.required.value())
                    option->required(true);
            }
        }
    }

    std::shared_ptr<CLI::App> app;

    for(auto& item : cmd_def_item_grp)
    {
        auto iter = cmd_map.find(item->id);
        if (iter == cmd_map.end())
            continue;

        const auto& cmd_def_item = std::get<CmdCommandItem>(item->data);

        if(cmd_def_item.head.parents.empty())
        {
            app = iter->second;
            continue;
        }
        else
        {
            for(auto& parent : cmd_def_item.head.parents)
            {
                auto parent_iter = cmd_map.find(parent);
                if(parent_iter == cmd_map.end())
                    continue;

                parent_iter->second->add_subcommand(iter->second);
                parent_iter->second->require_subcommand(1, 1);
            }
        }
    }

    if (app)
    {
        app->require_subcommand(0, 1);
        app->set_version_flag("-v, --version", DEV_CADDY_VERSION);
    }

    return app;
}

int main(int argc, char** argv)
{
    if (argc > 1)
    {
        std::vector<const CmdDefItem*> cmd_def_grp = GetCmdDefItemGrp();
        if(cmd_def_grp.empty())
            return -1;

        auto app = CreateCLI(cmd_def_grp);
        if(!app)
            return -1;

        try
        {
            app->parse(argc, argv);

            auto cmds = app->get_subcommands();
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
            return app->exit(error) == 0 ? 0 : 2;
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