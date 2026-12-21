#pragma once
#include <CTRPluginFramework.hpp>

namespace Nuzlocke
{
    void Init();                                         // charge le .bin
    void BuildMenu(CTRPluginFramework::PluginMenu &menu);
    bool Hud(const CTRPluginFramework::Screen &screen);  // callback OSD::Run
    void Save();
}
