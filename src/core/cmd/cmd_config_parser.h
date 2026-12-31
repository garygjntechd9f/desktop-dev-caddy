#pragma once

#include "cmd/cmd_def.h"
#include <nlohmann/json.hpp>

class cmdConfigParser
{
public:
    static std::optional<CmdDefItem> Run(const nlohmann::json& data);
};