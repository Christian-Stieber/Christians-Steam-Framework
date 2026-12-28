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

#include "Connection/Base.hpp"

#include <vector>

#include <boost/beast/core.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/ssl.hpp>
#include <boost/asio/ssl/stream.hpp>

/************************************************************************/
/*
 * The Websocket connection
 */

namespace SteamBot
{
    namespace Connection
    {
        class Websocket : public Base
        {
        private:
            boost::beast::websocket::stream<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> socket;
            std::vector<MutableBytes::value_type> readBuffer;

        public:
            Websocket();
            virtual ~Websocket();

        public:
            virtual void connect(std::string_view) override;
            virtual void disconnect() override;
            virtual MutableBytes readPacket() override;
            virtual void writePacket(ConstBytes) override;

            virtual void getLocalAddress(Endpoint&) const override;

            virtual void cancel() override;
        };
    }
}
