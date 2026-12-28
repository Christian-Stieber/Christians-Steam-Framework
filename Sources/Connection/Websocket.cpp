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

#include "Asio/Asio.hpp"
#include "Asio/SSL.hpp"
#include "Connection/Websocket.hpp"
#include "Connection/Serialize.hpp"
#include "Asio/Fiber.hpp"

#include <boost/log/trivial.hpp>
#include <boost/asio/ssl/host_name_verification.hpp>

/************************************************************************/

typedef SteamBot::Connection::Websocket Websocket;

/************************************************************************/

Websocket::Websocket()
	: socket(SteamBot::Asio::getIoContext(), SteamBot::getSslContext())
{
}

/************************************************************************/

Websocket::~Websocket() =default;

/************************************************************************/
/* "host" is address:port
 */

void Websocket::connect(std::string_view host)
{
    BOOST_LOG_TRIVIAL(debug) << "Websocket: connecting to " << host;
    
    auto pos=host.rfind(':');
    if (pos==decltype(host)::npos)
    {
        throw boost::system::system_error(boost::asio::error::invalid_argument);
    }
    const std::string hostname=std::string (host.substr(0, pos));

    {
        boost::asio::ip::tcp::resolver resolver(SteamBot::Asio::getIoContext());
        auto const results=resolver.async_resolve(hostname, host.substr(pos+1), boost::fibers::asio::yield);

        auto endpoint=boost::asio::async_connect(boost::beast::get_lowest_layer(socket), results, boost::fibers::asio::yield);
        if (endpoint==decltype(endpoint) {})
        {
            throw boost::system::system_error(boost::asio::error::connection_refused);
        }
    }

    if (!SSL_set_tlsext_host_name(socket.next_layer().native_handle(), hostname.c_str()))
    {
        throw boost::beast::system_error(static_cast<int>(::ERR_get_error()), boost::asio::error::get_ssl_category());
    }

    socket.next_layer().set_verify_callback(boost::asio::ssl::host_name_verification(hostname));
    socket.next_layer().async_handshake(boost::asio::ssl::stream_base::client, boost::fibers::asio::yield);

    socket.set_option(boost::beast::websocket::stream_base::decorator(
		[](boost::beast::websocket::request_type& req)
        {
            req.set(boost::beast::http::field::user_agent, BOOST_BEAST_VERSION_STRING);
        }));
    socket.async_handshake(host, "/cmsocket/", boost::fibers::asio::yield);
}

/************************************************************************/

void Websocket::disconnect()
{
    socket.async_close(boost::beast::websocket::close_code::none, boost::fibers::asio::yield);
}

/************************************************************************/

Websocket::MutableBytes Websocket::readPacket()
{
    while (true)
    {
        boost::beast::flat_buffer buffer;
        socket.async_read(buffer, boost::fibers::asio::yield);
        if (socket.got_binary())
        {
            auto data=static_cast <const std::byte *>(buffer.cdata().data());
            size_t size=buffer.cdata().size();
            BOOST_LOG_TRIVIAL(debug) << "Websocket: read packet with " << size << " bytes";
            readBuffer.clear();
            readBuffer.insert(readBuffer.end(), data, data+size);
            return readBuffer;
        }
        else
        {
            BOOST_LOG_TRIVIAL(error) << "Websocket: ignoring a received text message: " << boost::beast::make_printable(buffer.data());
        }
    }
}

/************************************************************************/

void Websocket::writePacket(Websocket::ConstBytes bytes)
{
    socket.binary(true);
    socket.async_write(boost::asio::buffer(bytes), boost::fibers::asio::yield);
}

/************************************************************************/

void Websocket::getLocalAddress(Endpoint& endpoint) const
{
	endpoint=boost::beast::get_lowest_layer(socket).local_endpoint();
}

/************************************************************************/

void Websocket::cancel()
{
	boost::system::error_code ec;
    boost::beast::get_lowest_layer(socket).cancel(ec);
}
