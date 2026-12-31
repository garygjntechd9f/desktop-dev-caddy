#pragma once

#include "cmd/cmd_def.h"

bool RegCmdDefItem(const CmdDefItem& item);

void UnRegCmdDefItem(const std::string& id);

const CmdDefItem* GetCmdDefItem(const std::string& id);

std::vector<const CmdDefItem*> GetCmdDefItemGrp();