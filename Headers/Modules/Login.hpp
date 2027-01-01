/*
 * This file is part of "Christians-Steam-Framework"
 * Copyright (C) 2023- Christian Stieber
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 3, or (at
 * your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; see the file LICENSE.  If not see
 * <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "SteamID.hpp"

#include <boost/json.hpp>

#include <optional>
#include <utility>
#include <chrono>

/************************************************************************/
/*
  * Note: when logging in, the LoginStatus is the last item that is
  * put into the Whiteboard -- so, when you get "LoggedIn", you
  * can safely retrieve things like the RefreshToken.
 */

namespace SteamBot
{
    namespace Modules
    {
        namespace Login
        {
            void use();

            namespace Whiteboard
            {
                enum class LoginStatus {
                    LoggedOut,
                    LoggingIn,
                    LoggedIn
                };

                enum class ClientSessionID : int32_t { };
                enum class CellID : uint32_t { };
                typedef SteamBot::SteamID SteamID;

                class LoginRefreshToken : public std::string
                {
                public:
                    template <typename ...ARGS> LoginRefreshToken(ARGS&&... args)
                        : std::string(std::forward<ARGS>(args)...)
                    {
                    }
                };

                class HeartbeatInterval : public std::chrono::milliseconds
                {
                public:
                    template <typename ...ARGS> HeartbeatInterval(ARGS&&... args)
                        : std::chrono::milliseconds(std::forward<ARGS>(args)...)
                    {
                    }
                };
            }
        }
    }
}

/************************************************************************/

namespace SteamBot
{
    namespace Modules
    {
        namespace Login
        {
            class ParsedToken
            {
            private:
                boost::json::object json;

            public:
                ParsedToken(std::string_view);
                ~ParsedToken();

            public:
                const boost::json::object& toJson() const
                {
                    return json;
                }
            };
        }
    }
}
