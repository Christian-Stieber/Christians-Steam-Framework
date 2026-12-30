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

#include "Connection/Endpoint.hpp"
#include "Asio/Fiber.hpp"

#include <span>

#include <boost/log/trivial.hpp>
#include <boost/asio/connect.hpp>

/************************************************************************/
/*
 * This is an abstract base that acts as an interface; it's bascially
 * the IConnection of SteamKit2.
 */

namespace SteamBot
{
    namespace Connection
    {
        class Base
        {
        public:
            typedef std::span<std::byte> MutableBytes;
            typedef std::span<const std::byte> ConstBytes;

            class Host
            {
                std::string_view hostSpec;			// hostname and port
                std::string_view::size_type pos;	// position of ':'
                boost::asio::ip::tcp::resolver::results_type resolved;

            public:
                ~Host();
                Host(std::string_view);

                std::string_view host() const { return hostSpec; }
                std::string_view name() const { return hostSpec.substr(0,pos); }
                std::string_view port() const { return hostSpec.substr(pos+1); }

                template <typename SOCKET>
                void connect(SOCKET &socket) const
                {
                    auto endpoint=boost::asio::async_connect(socket, resolved, boost::fibers::asio::yield);
                    if (endpoint==decltype(endpoint) {})
                    {
                        throw boost::system::system_error(boost::asio::error::connection_refused);
                    }
                    BOOST_LOG_TRIVIAL(info) << "transport connected to " << hostSpec;
                }
            };

        protected:
            Base();

        public:
            virtual ~Base();

        public:
            virtual void connect(const Host&) =0;
            virtual void disconnect() =0;
            virtual MutableBytes readPacket() =0;
            virtual void writePacket(ConstBytes) =0;

            virtual void getLocalAddress(Endpoint&) const =0;

        public:
            virtual void cancel() =0;
        };
    }
}

/************************************************************************/
/*
 * This is the base class for all Connection-related exceptions that
 * want to complain about something that was received from Steam.
 */

namespace SteamBot
{
    namespace Connection
    {
        class DataException { };
    }
}
