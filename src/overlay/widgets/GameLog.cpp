#include <stdafx.h>

#include "GameLog.h"
#include "../LocalizationStrings.h"

GameLog::GameLog()
    : Widget("Game Log")
    , m_logWindow("gamelog")
{
    SetLocalizedTitle("window.gamelog", "GameLog");
}

void GameLog::OnUpdate()
{
    m_logWindow.Draw({-FLT_MIN, -FLT_MIN});
}
