#pragma once

#include "cmd/cmd_def.h"

bool RegCmdDefItem(const CmdDefItem& item);

void UnRegCmdDefItem(const std::string& id);

const CmdDefItem* GetCmdDefItem(const std::string& id);

// Returns the root first, then children after their parent. Empty for an invalid tree.
std::vector<const CmdDefItem*> GetCmdDefItemGrp();
