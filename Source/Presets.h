#pragma once

#include <utility>
#include <vector>

namespace kapuka
{
// Cada preset parte dos valores por defeito (Orion Match) e altera so o que lista.
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

// Som anterior: cadeia completa com EQ e paralelos ligados. Os presets abaixo partem daqui.
inline std::vector<std::pair<const char*, float>> withParallels (std::vector<std::pair<const char*, float>> extra = {})
{
    std::vector<std::pair<const char*, float>> v
    {
        { "color", 0 }, { "drive", 50 }, { "harmFreq", 1 }, { "harm", 35 }, { "compMode", 1 }, { "comp", 50 },
        { "compMix", 90 }, { "lift", 30 }, { "eq40", 1.0f }, { "eq100", 0 }, { "eq3k", 0.5f }, { "eq10k", 0 }, { "eq20k", 0 },
        { "parTap", 0 }, { "sub", 30 }, { "low", 25 }, { "loud", 35 }, { "grit", 15 },
        { "eqOn", 1 }, { "subOn", 1 }, { "lowOn", 1 }, { "loudOn", 1 }, { "gritOn", 1 }
    };
    v.insert (v.end(), extra.begin(), extra.end());
    return v;
}

inline const std::vector<Preset>& getPresets()
{
    static const std::vector<Preset> list
    {
        { "Orion Match",    {} },
        { "Drum Bus Base",  withParallels() },
        { "Trap Pesado",    withParallels ({ { "color", 1 }, { "drive", 60 }, { "harmFreq", 0 }, { "harm", 45 }, { "eq40", 1.5f },
                                             { "eq3k", 1.5f }, { "sub", 45 }, { "loud", 50 }, { "grit", 20 } }) },
        { "Semba Trap",     withParallels ({ { "color", 2 }, { "drive", 50 }, { "harm", 30 }, { "comp", 45 }, { "eq100", 1.0f },
                                             { "eq40", 0.5f }, { "low", 35 }, { "loud", 30 } }) },
        { "Kick e 808",     withParallels ({ { "harmFreq", 0 }, { "harm", 40 }, { "compMode", 1 }, { "comp", 40 }, { "lift", 15 },
                                             { "eq10k", 0 }, { "sub", 40 }, { "low", 20 }, { "grit", 0 } }) },
        { "Tarola na Cara", withParallels ({ { "color", 0 }, { "harm", 20 }, { "lift", 45 }, { "eq3k", 2.5f }, { "eq10k", 1.5f },
                                             { "sub", 15 }, { "grit", 45 }, { "loud", 40 } }) },
        { "Suave",          withParallels ({ { "drive", 25 }, { "harm", 20 }, { "comp", 35 }, { "lift", 15 }, { "eq40", 0.5f },
                                             { "eq3k", 0.5f }, { "eq10k", 0.5f }, { "sub", 15 }, { "low", 15 }, { "loud", 15 }, { "grit", 0 } }) }
    };
    return list;
}
} // namespace kapuka
