#pragma once

#include "cmd/cmd_def.h"

bool RegCmdDef(const CmdDef& def);

void UnRegeCmdDef(const std::string& id);

const CmdDef* GetCmdDef(const std::string& id);

std::vector<const CmdDef*> GetCmdDefGrp();