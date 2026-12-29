#pragma once

#include "cmd/cmd_def.h"
#include <nlohmann/json.hpp>

class cmdConfigParser
{
public:
    std::optional<CmdDef> operator()(const nlohmann::json& data);
};