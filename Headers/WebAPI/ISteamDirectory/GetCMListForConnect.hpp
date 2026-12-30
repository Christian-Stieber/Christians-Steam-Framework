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

#include <chrono>
#include <vector>
#include <string>
#include <functional>
#include <memory>

#include <boost/json/value.hpp>

#include "Connection/Type.hpp"

/************************************************************************/

namespace SteamBot
{
    namespace WebAPI
    {
        namespace ISteamDirectory
        {
            class GetCMListForConnect
            {
            public:
                struct CM
                {
                    using Type=SteamBot::Connection::Type;
                    enum class Realm { Unknown, SteamGlobal };

                    std::string endpoint;
                    std::string legacy_endpoint;
                    std::string dc;
                    unsigned int load=0;
                    double wtd_load=0;
                    Realm realm=Realm::Unknown;
                    Type type=Type::Unknown;

                    CM(boost::json::object&);
                };

            public:
                std::chrono::steady_clock::time_point when=decltype(when)::clock::now();
                std::vector<CM> cms;

            public:
                GetCMListForConnect() = default;
                GetCMListForConnect(boost::json::value&);
                ~GetCMListForConnect();

            public:
                // Note: this MUST only be used on the Asio thread, so I'm not using the Waiter interface here
                typedef std::function<void(std::shared_ptr<const GetCMListForConnect>)> CallbackType;
                static void get(CallbackType);
            };
        }
    }
}
