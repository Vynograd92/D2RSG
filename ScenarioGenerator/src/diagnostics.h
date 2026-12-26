/*
 * This file is part of the random scenario generator for Disciples 2.
 * (https://github.com/VladimirMakeev/D2RSG)
 * Copyright (C) 2023 Vladimir Makeev.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <cstdint>
#include <cstring>
#include <functional>
#include <string>

namespace rsg {

// Receives short messages about generation progress and problems.
// Generator itself does not depend on any logging library.
using DiagnosticLog = std::function<void(const std::string&)>;

inline DiagnosticLog& diagnosticLog()
{
    static DiagnosticLog log;
    return log;
}

inline void logDiagnostic(const std::string& message)
{
    if (const auto& log{diagnosticLog()}) {
        log(message);
    }
}

// Checks exponent bits directly, does not depend on FPU state or compiler floating point mode
inline bool isFiniteValue(float value)
{
    std::uint32_t bits{};
    std::memcpy(&bits, &value, sizeof(bits));
    return (bits & 0x7f800000u) != 0x7f800000u;
}

} // namespace rsg
