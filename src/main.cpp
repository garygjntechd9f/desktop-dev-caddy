#include <cstdio>

#include <optional>
#include <filesystem>
#include <memory>
#include <iostream>
#include <unordered_map>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <type_traits>

#include <CLI/CLI.hpp>

#include "cmd/cmd_def.h"
#include "cmd/cmd_def_reg.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_opengl.h>

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"
#include <string_view>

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

static bool HasNonZeroSignificand(std::string_view input)
{
    const bool hex = input.find_first_of("xX") != std::string_view::npos;

    const auto end = input.find_first_of(hex ? "pP" : "eE");

    const auto significand = input.substr(0, end);

    const auto digits = hex
        ? "123456789abcdefABCDEF"
        : "123456789";

    return significand.find_first_of(digits) != std::string_view::npos;
}

template<CmdValueType T>
void BuildCLIOptionDomain(CLI::Option& option, const CmdDomain& domain)
{
    using ValueType = CmdValueType_t<T>;

    assert(T == domain.type);

    if constexpr (std::is_floating_point_v<ValueType>)
    {
        option.check([](const std::string& input) -> std::string
        {
            ValueType value{};

            if (!CLI::detail::lexical_cast(input, value) || !std::isfinite(value))
            {
                return "Expected a finite floating-point number";
            }

            if (value == ValueType{} && HasNonZeroSignificand(input))
            {
                return "Floating-point underflow " "(nonzero input rounded to zero)";
            }

            return {};
        }, "FLOAT");
    }
    else if constexpr (T == CmdValueType::Path)
    {
        option.check([](const std::string &input) -> std::string
        {
            if (input.empty())
                return "File path cannot be empty";

            return {};
        });
    }
    else
    {
        option.check(CLI::TypeValidator<ValueType>());
    }

    if constexpr (SupportsRange(T))
    {
        if (domain.range)
        {
            option.check(CLI::Range(
                std::get<ValueType>(domain.range->first),
                std::get<ValueType>(domain.range->second)));
        }
    }

    if (domain.defaultVal)
    {
        const auto& value = std::get<ValueType>(*domain.defaultVal);

        if constexpr (std::is_floating_point_v<ValueType>)
        {
            std::ostringstream text;

            text.imbue(std::locale::classic());

            text << std::setprecision(std::numeric_limits<ValueType>::max_digits10) << value;

            option.default_val(text.str());
        }
        else if constexpr (T == CmdValueType::Path)
        {
            option.default_val(value.u8string());
        }
        else
        {
            option.default_val(value);
        }
    }
}

template<std::size_t... I>
constexpr auto MakeDomainBuilders(std::index_sequence<I...>)
{
    return std::array{&BuildCLIOptionDomain<static_cast<CmdValueType>(I)>...};
}

static constexpr auto domainBuilders = MakeDomainBuilders(std::make_index_sequence<std::variant_size_v<CmdValue>>{});

template<typename P>
bool CreateOption(P& parent, const CmdDefItem& option_item)
{
    if (option_item.Category() != CmdDefItemCategory::option)
        return false;

    const auto &cmd_op = std::get<CmdOptionItem>(option_item.data);

    if (cmd_op.body.names.empty())
        return false;

    std::string name;
    for (int i = 0; i < cmd_op.body.names.size(); ++i)
    {
        name.append(cmd_op.body.names.at(i));
        if (i < cmd_op.body.names.size() - 1)
            name.append(",");
    }

    auto option = parent.add_option(name);

    const auto index = static_cast<std::size_t>(cmd_op.body.domain.type);
    if (index >= domainBuilders.size())
        return false;

    domainBuilders[index](*option, cmd_op.body.domain);

    if (cmd_op.head.required && cmd_op.head.required.value())
        option->required(true);

    return true;
}

std::shared_ptr<CLI::App> CreateCLI(const std::vector<const CmdDefItem*>& cmd_def_item_grp)
{
    std::shared_ptr<CLI::App> app;
    std::unordered_map<std::string, CLI::App*> cmd_map;

    for (const auto* item : cmd_def_item_grp)
    {
        if (!item || item->Category() != CmdDefItemCategory::cmd)
            return nullptr;

        const auto& cmd_def_item = std::get<CmdCommandItem>(item->data);

        if (cmd_def_item.body.names.empty())
            return nullptr;

        auto cmd = std::make_shared<CLI::App>(cmd_def_item.body.desc, cmd_def_item.body.names.front());

        for (int i = 1; i < cmd_def_item.body.names.size(); ++i)
        {
            cmd->alias(cmd_def_item.body.names.at(i));
        }

        for(auto& param : cmd_def_item.body.parameters)
        {
            if (param.Category() == CmdDefItemCategory::option)
            {
                if(!CreateOption(*cmd, param))
                    return nullptr;
            }
            else if (param.Category() == CmdDefItemCategory::option_group)
            {
                const auto &cmd_op_grp = std::get<CmdOptionGroupItem>(param.data);

                auto option_group = cmd->add_option_group(cmd_op_grp.body.name);
                for(auto& op : cmd_op_grp.body.options)
                {
                    if(!CreateOption(*option_group, op))
                        return nullptr;
                }

                if (auto *p = std::get_if<int>(&cmd_op_grp.head.require_option))
                {
                    option_group->require_option(*p);
                }
                else if (auto *p = std::get_if<std::pair<int, int>>(&cmd_op_grp.head.require_option))
                {
                    option_group->require_option(p->first, p->second);
                }
                else
                {
                    return nullptr;
                }
            }
        }

        const auto& parent = cmd_def_item.head.parent;
        if (!parent)
        {
            if (app)
                return nullptr;
            app = cmd;
        }
        else
        {
            const auto it = cmd_map.find(*parent);
            if (it == cmd_map.end())
                return nullptr;
            it->second->add_subcommand(cmd);
            it->second->require_subcommand(1, 1);
        }

        if (!cmd_map.emplace(item->id, cmd.get()).second)
            return nullptr;
    }

    if (app)
    {
        app->require_subcommand(0, 1);
        app->set_version_flag("-v, --version", DEV_CADDY_VERSION);
    }

    return app;
}

static bool HasValidCommandPath(const CLI::App& app)
{
    const CLI::App* current = &app;

    while (true)
    {
        const auto children = current->get_subcommands();

        if (children.empty())
            return true;

        if (children.size() != 1 ||
            children.front()->count() == 0)
            return false;

        current = children.front();
    }
}

int main(int argc, char** argv)
{
    if (argc > 1)
    {
        std::vector<const CmdDefItem*> cmd_def_grp = GetCmdDefItemGrp();
        if(cmd_def_grp.empty())
            return -1;

        std::shared_ptr<CLI::App> app;
        try
        {
            app = CreateCLI(cmd_def_grp);
        }
        catch (const CLI::Error& error)
        {
            std::cerr << error.what() << '\n';
            return -1;
        }
        if (!app)
            return -1;

        try
        {
            app->parse(argc, argv);

            if (!HasValidCommandPath(*app))
            {
                std::cerr << "Invalid command syntax.\n";
                return 2;
            }

            auto cmds = app->get_subcommands();
            if(cmds.size()!=1)
                return 1;

            auto cmd = cmds.front();
            if(cmd->get_name() == "json")
            {
                auto subcommands = cmd->get_subcommands();
                if (subcommands.size() != 1)
                    return 1;

                auto sub_cmd = subcommands.front();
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
                auto subcommands = cmd->get_subcommands();
                if (subcommands.size() != 1)
                    return 1;
                auto sub_cmd = subcommands.front();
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
