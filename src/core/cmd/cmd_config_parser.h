#pragma once

#include "cmd/cmd_def.h"
#include <nlohmann/json.hpp>

class cmdConfigParser
{
public:
    static bool IsValidCommand(const CmdDefItem& item);

    static std::optional<CmdDefItem> Run(const nlohmann::json& data);
};