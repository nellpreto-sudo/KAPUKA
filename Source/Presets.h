#pragma once

#include <initializer_list>
#include <utility>
#include <vector>

namespace kapuka
{
// Cada preset parte dos valores por defeito e altera so o que lista.
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<Preset>& getPresets()
{
    static const std::vector<Preset> list
    {
        { "Drum Bus Base", {} },
        { "Orion Match",   { { "color", 2 }, { "drive", 100 }, { "harm", 45 }, { "comp", 30 }, { "lift", 70 },
                             { "eq40", 2.5f }, { "eq100", 5.5f }, { "eq3k", 1.5f }, { "eq10k", 3.0f }, { "eq20k", 4.0f },
                             { "sub", 0 }, { "low", 35 }, { "loud", 45 }, { "grit", 15 }, { "parTap", 1 } } },
        { "Trap Pesado",   { { "color", 1 }, { "drive", 60 }, { "harmFreq", 0 }, { "harm", 45 }, { "eq40", 1.5f },
                             { "eq3k", 1.5f }, { "sub", 45 }, { "loud", 50 }, { "grit", 20 } } },
        { "Semba Trap",    { { "color", 2 }, { "drive", 50 }, { "harm", 30 }, { "comp", 45 }, { "eq100", 1.0f },
                             { "eq40", 0.5f }, { "low", 35 }, { "loud", 30 } } },
        { "Kick e 808",    { { "harmFreq", 0 }, { "harm", 40 }, { "compMode", 1 }, { "comp", 40 }, { "lift", 15 },
                             { "eq10k", 0 }, { "sub", 40 }, { "low", 20 }, { "grit", 0 } } },
        { "Tarola na Cara",{ { "color", 0 }, { "harm", 20 }, { "lift", 45 }, { "eq3k", 2.5f }, { "eq10k", 1.5f },
                             { "sub", 15 }, { "grit", 45 }, { "loud", 40 } } },
        { "Suave",         { { "drive", 25 }, { "harm", 20 }, { "comp", 35 }, { "lift", 15 }, { "eq40", 0.5f },
                             { "eq3k", 0.5f }, { "eq10k", 0.5f }, { "sub", 15 }, { "low", 15 }, { "loud", 15 }, { "grit", 0 } } }
    };
    return list;
}
} // namespace kapuka
