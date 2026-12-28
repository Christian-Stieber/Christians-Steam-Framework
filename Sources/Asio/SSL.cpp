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

#include "Asio/SSL.hpp"

/************************************************************************/

boost::asio::ssl::context& SteamBot::getSslContext()
{
    static boost::asio::ssl::context& sslContext=*([](){
        auto context=new boost::asio::ssl::context(boost::asio::ssl::context::tlsv12_client);
#ifndef _WIN32
        context->set_default_verify_paths();
        context->set_verify_mode(boost::asio::ssl::verify_peer | boost::asio::ssl::verify_fail_if_no_peer_cert);
#else
        // ToDo: Windows-openssl doesn't seem to have certificates?
        context->set_verify_mode(boost::asio::ssl::verify_none);
#endif
        return context;
    }());

    return sslContext;
}

