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
#include "Connection/Websocket.hpp"
#include "Connection/Serialize.hpp"
#include "Asio/Fiber.hpp"

#include <boost/log/trivial.hpp>

/************************************************************************/

typedef SteamBot::Connection::Websocket Websocket;

/************************************************************************/

namespace
{
    class PacketHeader
    {
    public:
        class InvalidMagicValueException : public SteamBot::Connection::DataException { };

    public:
		static constexpr size_t headerSize=4+4;
		static constexpr std::byte magicValue[4]={
			static_cast<std::byte>('V'),
			static_cast<std::byte>('T'),
			static_cast<std::byte>('0'),
			static_cast<std::byte>('1')
		};

    public:
		uint32_t length=0;			/* payload length */

	public:
		PacketHeader(size_t myLength)
			: length(static_cast<uint32_t>(myLength))
		{
		}

    public:
		PacketHeader(Websocket::ConstBytes data)
        {
            SteamBot::Connection::Deserializer deserializer(data);

            deserializer.get(length);

            const auto magicBytes=deserializer.getBytes(sizeof(magicValue));
            if (memcmp(magicValue, magicBytes.data(), sizeof(magicValue))!=0)
            {
                throw InvalidMagicValueException();
            }

            assert(deserializer.data.size()==0);
        }

    public:
		std::vector<std::byte> serialize() const
        {
            SteamBot::Connection::Serializer serializer;
            serializer.store(length);
            serializer.store(std::span<const std::byte, sizeof(magicValue)>(magicValue, sizeof(magicValue)));
            assert(serializer.result.size()==headerSize);
            return std::move(serializer.result);
        }
	};
}

/************************************************************************/

Websocket::Websocket()
	: socket(SteamBot::Asio::getIoContext())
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

    {
        boost::asio::ip::tcp::resolver resolver(SteamBot::Asio::getIoContext());
        auto const results=resolver.async_resolve(host.substr(0, pos), host.substr(pos+1), boost::fibers::asio::yield);
        auto endpoint=socket.next_layer().async_connect(results, boost::fibers::asio::yield);
        if (endpoint==decltype(endpoint) {})
        {
            throw boost::system::system_error(boost::asio::error::connection_refused);
        }
    }

    socket.set_option(boost::beast::websocket::stream_base::decorator(
		[](boost::beast::websocket::request_type& req)
        {
            req.set(boost::beast::http::field::user_agent, BOOST_BEAST_VERSION_STRING);
        }));
    
    socket.handshake(host, "/");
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
            readBuffer.resize(size);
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
    auto header=PacketHeader(bytes.size()).serialize();
    std::array<boost::asio::const_buffer, 2> buffers={ boost::asio::buffer(header), boost::asio::const_buffer(bytes.data(), bytes.size()) };
    socket.binary(true);
    socket.async_write(buffers, boost::fibers::asio::yield);
}

/************************************************************************/

void Websocket::getLocalAddress(Endpoint& endpoint) const
{
	endpoint=socket.next_layer().socket().local_endpoint();
}

/************************************************************************/

void Websocket::cancel()
{
	boost::system::error_code ec;
    socket.next_layer().socket().cancel(ec);
}
